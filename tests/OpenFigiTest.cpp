/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


// Tests of libopenfigi without network: ISIN, request bodies, answers,
// value classes and the checks done before a request. "jam test".


#include <math.h>
#include <stdio.h>

#include <Json.h>

#include <openfigi/Isin.h>
#include <openfigi/OpenFigi.h>

#include "Private.h"


using namespace OpenFigi;


static int32 sFailures = 0;
static int32 sChecks = 0;


static void
Check(bool condition, const char* what, int line)
{
	sChecks++;
	if (!condition) {
		sFailures++;
		fprintf(stderr, "FAILED (line %d): %s\n", line, what);
	}
}


#define CHECK(condition) Check((condition), #condition, __LINE__)


static BMessage
Parse(const char* json)
{
	BMessage message;
	if (BPrivate::BJson::Parse(json, message) != B_OK)
		fprintf(stderr, "invalid JSON in a test: %s\n", json);
	return message;
}


static void
TestIsin()
{
	CHECK(NormalizeIsin(" fr0000054470 ") == "FR0000054470");
	CHECK(NormalizeIsin(nullptr) == "");
	CHECK(IsValidIsin("FR0000054470"));
	CHECK(IsValidIsin("US0378331005"));
	CHECK(IsValidIsin("IE00B4L5Y983"));
	CHECK(!IsValidIsin("FR0000054471"));	// check digit
	CHECK(!IsValidIsin("FR000005447"));		// length
	CHECK(!IsValidIsin("1R0000054470"));	// country
	CHECK(!IsValidIsin("fr0000054470"));	// not normalized
	CHECK(!IsValidIsin(nullptr));
}


static void
TestMappingBody()
{
	Filter filter;
	filter.SetExchangeCode("FP");
	filter.SetStrike(kUnbounded, 100.5);
	filter.SetExpiration("2026-01-01", nullptr);
	MappingJob jobs[] = {
		MappingJob(kIdIsin, "FR0000054470", &filter),
		MappingJob(kIdTicker, "A \"quoted\" ticker")
	};
	BString body;
	CHECK(MappingBody(jobs, 2, body) == B_OK);

	BMessage json = Parse(body.String());
	BMessage first;
	BMessage second;
	CHECK(FindItem(json, 0, first));
	CHECK(FindItem(json, 1, second));
	CHECK(BString(first.GetString("idType", "")) == "ID_ISIN");
	CHECK(BString(first.GetString("idValue", "")) == "FR0000054470");
	CHECK(BString(first.GetString("exchCode", "")) == "FP");
	CHECK(!first.HasString("micCode"));
	BMessage strike;
	CHECK(first.FindMessage("strike", &strike) == B_OK);
	CHECK(strike.GetDouble("1", 0) == 100.5);
	CHECK(!strike.HasDouble("0"));			// null
	BMessage expiration;
	CHECK(first.FindMessage("expiration", &expiration) == B_OK);
	CHECK(BString(expiration.GetString("0", "")) == "2026-01-01");
	CHECK(BString(second.GetString("idValue", "")) == "A \"quoted\" ticker");
	CHECK(!second.HasString("exchCode"));
}


static void
TestSearchBody()
{
	Filter filter;
	filter.SetMarketSector("Equity");
	filter.SetSecurityType2("Common Stock");
	filter.SetIncludeUnlistedEquities(true);
	BString body;
	CHECK(SearchBody("total energies", &filter, "abc", body) == B_OK);
	BMessage json = Parse(body.String());
	CHECK(BString(json.GetString("query", "")) == "total energies");
	CHECK(BString(json.GetString("start", "")) == "abc");
	CHECK(BString(json.GetString("marketSecDes", "")) == "Equity");
	CHECK(BString(json.GetString("securityType2", "")) == "Common Stock");
	CHECK(json.GetBool("includeUnlistedEquities", false));

	// Filter endpoint without query nor filter: an empty object.
	CHECK(SearchBody(nullptr, nullptr, nullptr, body) == B_OK);
	CHECK(body == "{}");
}


static void
TestReadMapping()
{
	BMessage json = Parse("["
		"{\"data\":[{\"figi\":\"BBG000BJT0W8\",\"name\":\"TOTALENERGIES SE\","
			"\"ticker\":\"TTE\",\"exchCode\":\"FP\",\"compositeFIGI\":"
			"\"BBG000BJT0R4\",\"securityType\":\"Common Stock\","
			"\"marketSector\":\"Equity\",\"shareClassFIGI\":\"BBG001S5TQ52\","
			"\"securityType2\":\"Common Stock\",\"securityDescription\":"
			"\"TTE\",\"metadata\":null},"
			"{\"figi\":\"BBG000BJT1J9\",\"exchCode\":\"GR\"},"
			"{\"name\":\"no FIGI\"}]},"
		"{\"warning\":\"No identifier found.\"},"
		"{\"error\":\"Invalid idType.\"}]");
	MappingResult results[3];
	CHECK(ReadMapping(json, results, 3) == B_OK);

	CHECK(results[0].Status() == B_OK);
	CHECK(results[0].CountListings() == 2);		// the one without FIGI left
	const Listing* listing = results[0].ListingAt(0);
	CHECK(listing != nullptr);
	if (listing != nullptr) {
		CHECK(BString(listing->Figi()) == "BBG000BJT0W8");
		CHECK(BString(listing->Name()) == "TOTALENERGIES SE");
		CHECK(BString(listing->Ticker()) == "TTE");
		CHECK(BString(listing->ExchangeCode()) == "FP");
		CHECK(BString(listing->CompositeFigi()) == "BBG000BJT0R4");
		CHECK(BString(listing->ShareClassFigi()) == "BBG001S5TQ52");
		CHECK(BString(listing->Metadata()) == "");
	}
	CHECK(results[0].ListingAt(2) == nullptr);
	CHECK(results[0].ListingAt(-1) == nullptr);

	CHECK(results[1].Status() == B_ENTRY_NOT_FOUND);
	CHECK(BString(results[1].Message()) == "No identifier found.");
	CHECK(results[2].Status() == B_ERROR);
	CHECK(BString(results[2].Message()) == "Invalid idType.");

	// Fewer answers than jobs.
	MappingResult more[4];
	CHECK(ReadMapping(json, more, 4) == B_BAD_DATA);
}


static void
TestReadSearch()
{
	SearchResult result;
	CHECK(ReadSearch(Parse("{\"data\":[{\"figi\":\"BBG000BJT0W8\"}],"
		"\"next\":\"QW9X\"}"), result) == B_OK);
	CHECK(result.CountListings() == 1);
	CHECK(result.HasNext());
	CHECK(BString(result.Next()) == "QW9X");
	CHECK(result.Total() == -1);

	CHECK(ReadSearch(Parse("{\"data\":[],\"total\":29930312}"), result)
		== B_OK);
	CHECK(result.CountListings() == 0);
	CHECK(!result.HasNext());
	CHECK(result.Total() == 29930312);

	CHECK(ReadSearch(Parse("{\"error\":\"x\"}"), result) == B_BAD_DATA);
}


static void
TestReadValues()
{
	BStringList values;
	CHECK(ReadValues(Parse("{\"values\":[\"FP\",\"GR\",\"US\"]}"), values)
		== B_OK);
	CHECK(values.CountStrings() == 3);
	CHECK(values.StringAt(0) == "FP");
	CHECK(ReadValues(Parse("{}"), values) == B_BAD_DATA);
}


static void
TestListingMessage()
{
	BMessage json = Parse("{\"figi\":\"BBG000BJT0W8\",\"name\":\"A\","
		"\"exchCode\":\"FP\"}");
	Listing listing;
	CHECK(listing.ReadFrom(json) == B_OK);
	BMessage message;
	CHECK(listing.WriteTo(message) == B_OK);
	Listing copy;
	CHECK(copy.ReadFrom(message) == B_OK);
	CHECK(BString(copy.Figi()) == "BBG000BJT0W8");
	CHECK(BString(copy.ExchangeCode()) == "FP");
	CHECK(BString(copy.Ticker()) == "");

	Listing empty;
	CHECK(empty.ReadFrom(BMessage()) == B_BAD_DATA);

	// Copies are independent.
	Listing assigned;
	assigned = copy;
	CHECK(BString(assigned.Name()) == "A");
}


static void
TestFilter()
{
	Filter filter;
	CHECK(filter.IsEmpty());
	filter.SetCurrency("EUR");
	CHECK(!filter.IsEmpty());
	CHECK(BString(filter.Currency()) == "EUR");
	Filter copy(filter);
	filter.Clear();
	CHECK(filter.IsEmpty());
	CHECK(BString(copy.Currency()) == "EUR");
	filter.SetCoupon(kUnbounded, kUnbounded);
	CHECK(filter.IsEmpty());
	filter.SetSecurityType(nullptr);
	CHECK(filter.IsEmpty());
}


static void
TestClient()
{
	Client client;
	CHECK(!client.HasApiKey());
	CHECK(client.MaxJobsPerRequest() == 10);
	CHECK(client.SearchRequestsPerMinute() == 5);
	client.SetApiKey("  key  ");
	CHECK(client.HasApiKey());
	CHECK(BString(client.ApiKey()) == "key");
	CHECK(client.MaxJobsPerRequest() == 100);
	CHECK(client.MappingRequestsPerMinute() == 250);
	client.SetApiKey("");
	CHECK(!client.HasApiKey());

	// Checks before any request: no network needed.
	MappingResult result;
	ErrorDetails details;
	CHECK(client.MapIsin("FR0000054471", result, nullptr, &details)
		== B_BAD_VALUE);
	SearchResult search;
	CHECK(client.Search("", search) == B_BAD_VALUE);
	CHECK(client.Search("a b c d e f g h i j k l m", search) == B_BAD_VALUE);
	CHECK(client.Search(nullptr, search) == B_BAD_VALUE);
	BStringList values;
	CHECK(client.MappingValues("../x", values) == B_BAD_VALUE);
	CHECK(client.MappingValues("", values) == B_BAD_VALUE);

	MappingJob jobs[11] = {
		MappingJob(kIdIsin, "A"), MappingJob(kIdIsin, "A"),
		MappingJob(kIdIsin, "A"), MappingJob(kIdIsin, "A"),
		MappingJob(kIdIsin, "A"), MappingJob(kIdIsin, "A"),
		MappingJob(kIdIsin, "A"), MappingJob(kIdIsin, "A"),
		MappingJob(kIdIsin, "A"), MappingJob(kIdIsin, "A"),
		MappingJob(kIdIsin, "A")
	};
	MappingResult results[11];
	CHECK(client.Map(jobs, 11, results) == kErrorTooManyJobs);
	CHECK(client.Map(jobs, 0, results) == B_BAD_VALUE);

	CHECK(CountTerms("  total   energies ") == 2);
	CHECK(CountTerms("") == 0);
	CHECK(BString(ErrorString(kErrorRateLimited)).Length() > 0);
}


int
main()
{
	TestIsin();
	TestMappingBody();
	TestSearchBody();
	TestReadMapping();
	TestReadSearch();
	TestReadValues();
	TestListingMessage();
	TestFilter();
	TestClient();

	printf("%d checks, %d failed\n", (int)sChecks, (int)sFailures);
	return sFailures == 0 ? 0 : 1;
}
