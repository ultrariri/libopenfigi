/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


// Request bodies, written by BJsonTextWriter of Haiku, and answers, read
// by BJson into BMessages (both in the static libshared.a, with private
// headers).


#include "Private.h"

#include <math.h>

#include <DataIO.h>
#include <JsonTextWriter.h>


using BPrivate::BJsonTextWriter;
using BPrivate::BJsonWriter;


namespace OpenFigi {


static void
WriteString(BJsonWriter& writer, const char* name, const BString& value)
{
	if (value.IsEmpty())
		return;
	writer.WriteObjectName(name);
	writer.WriteString(value.String());
}


static void
WriteNumber(BJsonWriter& writer, double value)
{
	if (isnan(value))
		writer.WriteNull();
	else
		writer.WriteDouble(value);
}


static void
WriteRange(BJsonWriter& writer, const char* name, const Range& range)
{
	if (!range.IsSet())
		return;
	writer.WriteObjectName(name);
	writer.WriteArrayStart();
	WriteNumber(writer, range.from);
	WriteNumber(writer, range.to);
	writer.WriteArrayEnd();
}


static void
WriteDate(BJsonWriter& writer, const BString& date)
{
	if (date.IsEmpty())
		writer.WriteNull();
	else
		writer.WriteString(date.String());
}


static void
WriteDateRange(BJsonWriter& writer, const char* name, const DateRange& range)
{
	if (!range.IsSet())
		return;
	writer.WriteObjectName(name);
	writer.WriteArrayStart();
	WriteDate(writer, range.from);
	WriteDate(writer, range.to);
	writer.WriteArrayEnd();
}


// The members of the filters, in the object being written.
static void
WriteFilter(BJsonWriter& writer, const Filter& filter)
{
	const auto& data = Private::Of(filter);
	WriteString(writer, "exchCode", data.exchangeCode);
	WriteString(writer, "micCode", data.micCode);
	WriteString(writer, "currency", data.currency);
	WriteString(writer, "marketSecDes", data.marketSector);
	WriteString(writer, "securityType", data.securityType);
	WriteString(writer, "securityType2", data.securityType2);
	WriteString(writer, "stateCode", data.stateCode);
	WriteString(writer, "optionType", data.optionType);
	if (data.includeUnlisted) {
		writer.WriteObjectName("includeUnlistedEquities");
		writer.WriteTrue();
	}
	WriteRange(writer, "strike", data.strike);
	WriteRange(writer, "contractSize", data.contractSize);
	WriteRange(writer, "coupon", data.coupon);
	WriteDateRange(writer, "expiration", data.expiration);
	WriteDateRange(writer, "maturity", data.maturity);
}


// The text written, once the writer is complete.
static status_t
Finish(BJsonTextWriter& writer, BMallocIO& output, BString& json)
{
	writer.Complete();
	status_t status = writer.ErrorStatus();
	if (status != B_OK)
		return status;
	json.SetTo(static_cast<const char*>(output.Buffer()),
		output.BufferLength());
	if (json.Length() != (int32)output.BufferLength())
		return B_NO_MEMORY;
	return B_OK;
}


status_t
MappingBody(const MappingJob* jobs, int32 count, BString& json)
{
	BMallocIO output;
	BJsonTextWriter writer(&output);
	writer.WriteArrayStart();
	for (int32 i = 0; i < count; i++) {
		const auto& job = Private::Of(jobs[i]);
		writer.WriteObjectStart();
		writer.WriteObjectName("idType");
		writer.WriteString(job.idType.String());
		writer.WriteObjectName("idValue");
		writer.WriteString(job.idValue.String());
		WriteFilter(writer, job.filter);
		writer.WriteObjectEnd();
	}
	writer.WriteArrayEnd();
	return Finish(writer, output, json);
}


status_t
SearchBody(const char* query, const Filter* filter, const char* start,
	BString& json)
{
	BMallocIO output;
	BJsonTextWriter writer(&output);
	writer.WriteObjectStart();
	if (query != nullptr) {
		writer.WriteObjectName("query");
		writer.WriteString(query);
	}
	if (start != nullptr && start[0] != '\0') {
		writer.WriteObjectName("start");
		writer.WriteString(start);
	}
	if (filter != nullptr)
		WriteFilter(writer, *filter);
	writer.WriteObjectEnd();
	return Finish(writer, output, json);
}


bool
FindItem(const BMessage& array, int32 index, BMessage& item)
{
	BString name;
	name << index;
	return array.FindMessage(name.String(), &item) == B_OK;
}


void
ReadListings(const BMessage& data, std::vector<Listing>& listings)
{
	BMessage item;
	for (int32 i = 0; FindItem(data, i, item); i++) {
		Listing listing;
		if (listing.ReadFrom(item) == B_OK)
			listings.push_back(listing);
	}
}


status_t
ReadMapping(const BMessage& json, MappingResult* results, int32 count)
{
	for (int32 i = 0; i < count; i++) {
		auto& result = Private::Of(results[i]);
		result.status = B_NO_INIT;
		result.message = "";
		result.listings.clear();

		BMessage answer;
		if (!FindItem(json, i, answer)) {
			// Fewer answers than jobs: the answer is not the one expected.
			return B_BAD_DATA;
		}
		BMessage data;
		const char* text;
		if (answer.FindMessage("data", &data) == B_OK) {
			ReadListings(data, result.listings);
			result.status = result.listings.empty() ? B_ENTRY_NOT_FOUND : B_OK;
		} else if (answer.FindString("warning", &text) == B_OK) {
			result.status = B_ENTRY_NOT_FOUND;
			result.message = text;
		} else if (answer.FindString("error", &text) == B_OK) {
			result.status = B_ERROR;
			result.message = text;
		} else
			return B_BAD_DATA;
	}
	return B_OK;
}


status_t
ReadSearch(const BMessage& json, SearchResult& result)
{
	auto& data = Private::Of(result);
	data.listings.clear();
	data.next = "";
	data.total = -1;

	BMessage listings;
	if (json.FindMessage("data", &listings) != B_OK)
		return B_BAD_DATA;
	ReadListings(listings, data.listings);
	data.next = json.GetString("next", "");
	double total;
	if (json.FindDouble("total", &total) == B_OK)
		data.total = (int64)total;
	return B_OK;
}


status_t
ReadValues(const BMessage& json, BStringList& values)
{
	values.MakeEmpty();
	BMessage array;
	if (json.FindMessage("values", &array) != B_OK)
		return B_BAD_DATA;
	for (int32 i = 0; ; i++) {
		BString name;
		name << i;
		const char* value;
		if (array.FindString(name.String(), &value) != B_OK)
			break;
		if (!values.Add(value))
			return B_NO_MEMORY;
	}
	return B_OK;
}


int32
CountTerms(const char* query)
{
	int32 count = 0;
	bool inTerm = false;
	for (const char* c = query; *c != '\0'; c++) {
		bool space = *c == ' ' || *c == '\t' || *c == '\n';
		if (!space && !inTerm)
			count++;
		inTerm = !space;
	}
	return count;
}


}	// namespace OpenFigi
