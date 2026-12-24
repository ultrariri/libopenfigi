/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


#include "Private.h"

#include <memory>
#include <new>

#include <Autolock.h>
#include <OS.h>

#include <openfigi/Isin.h>


namespace OpenFigi {


// Limits of OpenFIGI (https://www.openfigi.com/api/documentation).
static const int32 kMaxJobsWithKey = 100;
static const int32 kMaxJobsWithoutKey = 10;
static const int32 kMappingRateWithKey = 250;
static const int32 kMappingRateWithoutKey = 25;
static const int32 kSearchRateWithKey = 20;
static const int32 kSearchRateWithoutKey = 5;
static const int32 kMaxQueryTerms = 12;


Client::Client()
	:
	fData(new Data)
{
}


Client::Client(const char* apiKey)
	:
	fData(new Data)
{
	SetApiKey(apiKey);
}


Client::Client(const Client& other)
	:
	fData(new Data)
{
	BAutolock lock(other.fData->lock);
	fData->apiKey = other.fData->apiKey;
	fData->timeout = other.fData->timeout;
}


Client::~Client()
{
	delete fData;
}


Client&
Client::operator=(const Client& other)
{
	if (this == &other)
		return *this;
	BString apiKey;
	bigtime_t timeout;
	{
		BAutolock lock(other.fData->lock);
		apiKey = other.fData->apiKey;
		timeout = other.fData->timeout;
	}
	BAutolock lock(fData->lock);
	fData->apiKey = apiKey;
	fData->timeout = timeout;
	return *this;
}


void
Client::SetApiKey(const char* apiKey)
{
	BAutolock lock(fData->lock);
	fData->apiKey = apiKey != nullptr ? apiKey : "";
	fData->apiKey.Trim();
}


const char*
Client::ApiKey() const
{
	// The string stays valid until the next SetApiKey().
	BAutolock lock(fData->lock);
	return fData->apiKey.String();
}


bool
Client::HasApiKey() const
{
	BAutolock lock(fData->lock);
	return !fData->apiKey.IsEmpty();
}


void
Client::SetTimeout(bigtime_t timeout)
{
	BAutolock lock(fData->lock);
	fData->timeout = timeout > 0 ? timeout : 20000000;
}


bigtime_t
Client::Timeout() const
{
	BAutolock lock(fData->lock);
	return fData->timeout;
}


int32
Client::MaxJobsPerRequest() const
{
	return HasApiKey() ? kMaxJobsWithKey : kMaxJobsWithoutKey;
}


int32
Client::MappingRequestsPerMinute() const
{
	return HasApiKey() ? kMappingRateWithKey : kMappingRateWithoutKey;
}


int32
Client::SearchRequestsPerMinute() const
{
	return HasApiKey() ? kSearchRateWithKey : kSearchRateWithoutKey;
}


// The key and the timeout, read once for a request.
static void
Settings(const Client& client, BString& apiKey, bigtime_t& timeout)
{
	auto& data = Private::Of(client);
	BAutolock lock(data.lock);
	apiKey = data.apiKey;
	timeout = data.timeout;
}


status_t
Client::Map(const MappingJob* jobs, int32 count, MappingResult* results,
	ErrorDetails* details) const
{
	SetDetails(details, 0, 0, nullptr);
	if (jobs == nullptr || results == nullptr || count <= 0)
		return B_BAD_VALUE;
	if (count > MaxJobsPerRequest())
		return kErrorTooManyJobs;

	BString apiKey;
	bigtime_t timeout;
	Settings(*this, apiKey, timeout);
	BString body;
	status_t status = MappingBody(jobs, count, body);
	if (status != B_OK)
		return status;
	BMessage json;
	status = Request("/v3/mapping", &body, apiKey, timeout, json, details);
	if (status != B_OK)
		return status;
	return ReadMapping(json, results, count);
}


status_t
Client::Map(const MappingJob& job, MappingResult& result,
	ErrorDetails* details) const
{
	return Map(&job, 1, &result, details);
}


status_t
Client::MapIsin(const char* isin, MappingResult& result, const Filter* filter,
	ErrorDetails* details) const
{
	SetDetails(details, 0, 0, nullptr);
	BString normalized = NormalizeIsin(isin);
	if (!IsValidIsin(normalized.String()))
		return B_BAD_VALUE;

	MappingJob job(kIdIsin, normalized.String(), filter);
	status_t status = Map(job, result, details);
	if (status != B_OK)
		return status;
	return result.Status();
}


static status_t
SearchRequest(const Client& client, const char* path, const char* query,
	SearchResult& result, const Filter* filter, const char* start,
	ErrorDetails* details)
{
	BString apiKey;
	bigtime_t timeout;
	Settings(client, apiKey, timeout);
	BString body;
	status_t status = SearchBody(query, filter, start, body);
	if (status != B_OK)
		return status;
	BMessage json;
	status = Request(path, &body, apiKey, timeout, json, details);
	if (status != B_OK)
		return status;
	return ReadSearch(json, result);
}


status_t
Client::Search(const char* query, SearchResult& result, const Filter* filter,
	const char* start, ErrorDetails* details) const
{
	SetDetails(details, 0, 0, nullptr);
	if (query == nullptr)
		return B_BAD_VALUE;
	int32 terms = CountTerms(query);
	if (terms == 0 || terms > kMaxQueryTerms)
		return B_BAD_VALUE;
	return SearchRequest(*this, "/v3/search", query, result, filter, start,
		details);
}


status_t
Client::FilterSearch(const char* query, SearchResult& result,
	const Filter* filter, const char* start, ErrorDetails* details) const
{
	SetDetails(details, 0, 0, nullptr);
	if (query != nullptr && CountTerms(query) > kMaxQueryTerms)
		return B_BAD_VALUE;
	if (query != nullptr && CountTerms(query) == 0)
		query = nullptr;
	return SearchRequest(*this, "/v3/filter", query, result, filter, start,
		details);
}


status_t
Client::MappingValues(const char* key, BStringList& values,
	ErrorDetails* details) const
{
	SetDetails(details, 0, 0, nullptr);
	values.MakeEmpty();
	// The key goes in the path: letters and digits only.
	if (key == nullptr || key[0] == '\0')
		return B_BAD_VALUE;
	for (const char* c = key; *c != '\0'; c++) {
		bool letter = (*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z');
		bool digit = *c >= '0' && *c <= '9';
		if (!letter && !digit)
			return B_BAD_VALUE;
	}

	BString apiKey;
	bigtime_t timeout;
	Settings(*this, apiKey, timeout);
	BString path("/v3/mapping/values/");
	path << key;
	BMessage json;
	status_t status = Request(path.String(), nullptr, apiKey, timeout, json,
		details);
	if (status != B_OK)
		return status;
	return ReadValues(json, values);
}


// #pragma mark - Asynchronous requests


namespace {


struct Work {
	enum Kind { kMap, kSearch };

			Kind				kind;
			Client				client;
			MappingJob			job;
			BString				query;
			Filter				filter;
			bool				hasFilter;
			BString				start;
			BMessenger			target;
			BMessage			reply;

								Work(Kind kind, const Client& client,
									const MappingJob& job)
									:
									kind(kind), client(client), job(job),
									hasFilter(false)
								{
								}
};


}	// namespace


static status_t
AddListing(BMessage& reply, const Listing& listing)
{
	BMessage item;
	status_t status = listing.WriteTo(item);
	if (status == B_OK)
		status = reply.AddMessage("listing", &item);
	return status;
}


static status_t
WorkThread(void* cookie)
{
	std::unique_ptr<Work> work(static_cast<Work*>(cookie));
	BMessage& reply = work->reply;
	ErrorDetails details;
	status_t status;

	if (work->kind == Work::kMap) {
		MappingResult result;
		status = work->client.Map(work->job, result, &details);
		if (status == B_OK) {
			status = result.Status();
			if (result.Message()[0] != '\0')
				reply.AddString("message", result.Message());
			for (int32 i = 0; i < result.CountListings(); i++)
				AddListing(reply, *result.ListingAt(i));
		}
	} else {
		SearchResult result;
		status = work->client.Search(work->query.String(), result,
			work->hasFilter ? &work->filter : nullptr,
			work->start.IsEmpty() ? nullptr : work->start.String(), &details);
		if (status == B_OK) {
			for (int32 i = 0; i < result.CountListings(); i++)
				AddListing(reply, *result.ListingAt(i));
			if (result.HasNext())
				reply.AddString("next", result.Next());
		}
	}

	reply.AddInt32("status", status);
	if (status != B_OK) {
		if (details.HttpStatus() != 0)
			reply.AddInt32("httpStatus", details.HttpStatus());
		if (details.RetryAfter() != 0)
			reply.AddInt32("retryAfter", details.RetryAfter());
		if (details.Message()[0] != '\0' && !reply.HasString("message"))
			reply.AddString("message", details.Message());
	}
	// The target may be gone (window closed): nothing to do then.
	work->target.SendMessage(&reply);
	return B_OK;
}


static status_t
StartWork(Work* work)
{
	thread_id thread = spawn_thread(WorkThread, "OpenFIGI request",
		B_NORMAL_PRIORITY, work);
	if (thread < 0) {
		delete work;
		return thread;
	}
	status_t status = resume_thread(thread);
	if (status != B_OK) {
		// Never started: its data is still ours.
		kill_thread(thread);
		delete work;
	}
	return status;
}


status_t
Client::StartMap(const MappingJob& job, const BMessenger& target,
	const BMessage& reply) const
{
	if (!target.IsValid())
		return B_BAD_VALUE;
	Work* work = new(std::nothrow) Work(Work::kMap, *this, job);
	if (work == nullptr)
		return B_NO_MEMORY;
	work->target = target;
	work->reply = reply;
	return StartWork(work);
}


status_t
Client::StartSearch(const char* query, const Filter* filter, const char* start,
	const BMessenger& target, const BMessage& reply) const
{
	if (!target.IsValid() || query == nullptr)
		return B_BAD_VALUE;
	int32 terms = CountTerms(query);
	if (terms == 0 || terms > kMaxQueryTerms)
		return B_BAD_VALUE;
	Work* work = new(std::nothrow) Work(Work::kSearch, *this,
		MappingJob(nullptr, nullptr));
	if (work == nullptr)
		return B_NO_MEMORY;
	work->query = query;
	if (filter != nullptr) {
		work->filter = *filter;
		work->hasFilter = true;
	}
	work->start = start != nullptr ? start : "";
	work->target = target;
	work->reply = reply;
	return StartWork(work);
}


}	// namespace OpenFigi
