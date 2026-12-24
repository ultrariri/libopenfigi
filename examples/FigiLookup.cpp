/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


// figi-lookup: an example of libopenfigi.
//
//	figi-lookup <ISIN>					listings of an ISIN
//	figi-lookup -s <words> [-x <exchCode>]	search by key words
//
// The API key, optional, comes from the environment variable
// OPENFIGI_API_KEY: the application decides where the key is kept.


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <openfigi/Isin.h>
#include <openfigi/OpenFigi.h>


using namespace OpenFigi;


static void
PrintListing(const Listing& listing)
{
	printf("%-14s %-8s %-4s %-14s %s\n", listing.Figi(), listing.Ticker(),
		listing.ExchangeCode(), listing.SecurityType(), listing.Name());
}


static int
Fail(status_t status, const ErrorDetails& details)
{
	fprintf(stderr, "figi-lookup: %s", ErrorString(status));
	if (details.HttpStatus() != 0)
		fprintf(stderr, " (HTTP %d)", (int)details.HttpStatus());
	if (details.RetryAfter() != 0)
		fprintf(stderr, ", retry in %d s", (int)details.RetryAfter());
	if (details.Message()[0] != '\0')
		fprintf(stderr, ": %s", details.Message());
	fprintf(stderr, "\n");
	return 1;
}


int
main(int argc, char** argv)
{
	const char* words = nullptr;
	const char* exchange = nullptr;
	const char* isin = nullptr;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-s") == 0 && i + 1 < argc)
			words = argv[++i];
		else if (strcmp(argv[i], "-x") == 0 && i + 1 < argc)
			exchange = argv[++i];
		else if (argv[i][0] != '-')
			isin = argv[i];
		else {
			isin = nullptr;
			words = nullptr;
			break;
		}
	}
	if ((isin == nullptr) == (words == nullptr)) {
		fprintf(stderr, "Usage: figi-lookup <ISIN>\n"
			"       figi-lookup -s <words> [-x <exchCode>]\n"
			"The API key, optional, is read from OPENFIGI_API_KEY.\n");
		return 2;
	}

	Client client(getenv("OPENFIGI_API_KEY"));
	ErrorDetails details;
	Filter filter;
	if (exchange != nullptr)
		filter.SetExchangeCode(exchange);

	if (isin != nullptr) {
		MappingResult result;
		status_t status = client.MapIsin(isin, result, &filter, &details);
		if (status == B_BAD_VALUE) {
			fprintf(stderr, "figi-lookup: invalid ISIN\n");
			return 1;
		}
		if (status != B_OK)
			return Fail(status, details);
		for (int32 i = 0; i < result.CountListings(); i++)
			PrintListing(*result.ListingAt(i));
		return 0;
	}

	SearchResult result;
	status_t status = client.Search(words, result, &filter, nullptr, &details);
	if (status != B_OK)
		return Fail(status, details);
	for (int32 i = 0; i < result.CountListings(); i++)
		PrintListing(*result.ListingAt(i));
	if (result.HasNext())
		printf("(more results: next page \"%s\")\n", result.Next());
	return 0;
}
