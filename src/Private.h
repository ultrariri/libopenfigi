/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */
#ifndef _OPENFIGI_PRIVATE_H
#define _OPENFIGI_PRIVATE_H


// Data of the public classes (pimpl: the public headers hold a pointer
// only, so that fields can be added without breaking the binary interface),
// and the internal functions shared by the sources and the tests.


#include <vector>

#include <Locker.h>

#include <openfigi/OpenFigi.h>


namespace OpenFigi {


struct Range {
			double				from;
			double				to;

								Range();
			bool				IsSet() const;
};


struct DateRange {
			BString				from;
			BString				to;

			bool				IsSet() const;
};


class ErrorDetails::Data {
public:
			int32				httpStatus = 0;
			int32				retryAfter = 0;
			BString				message;
};


class Filter::Data {
public:
			BString				exchangeCode;
			BString				micCode;
			BString				currency;
			BString				marketSector;
			BString				securityType;
			BString				securityType2;
			BString				stateCode;
			BString				optionType;
			bool				includeUnlisted = false;
			Range				strike;
			Range				contractSize;
			Range				coupon;
			DateRange			expiration;
			DateRange			maturity;
};


class Listing::Data {
public:
			BString				figi;
			BString				name;
			BString				ticker;
			BString				exchangeCode;
			BString				marketSector;
			BString				securityType;
			BString				securityType2;
			BString				securityDescription;
			BString				compositeFigi;
			BString				shareClassFigi;
			BString				metadata;
};


class MappingJob::Data {
public:
			BString				idType;
			BString				idValue;
			Filter				filter;
};


class MappingResult::Data {
public:
			status_t			status = B_NO_INIT;
			BString				message;
			std::vector<Listing> listings;
};


class SearchResult::Data {
public:
			std::vector<Listing> listings;
			BString				next;
			int64				total = -1;
};


class Client::Data {
public:
			// The key may change while other threads send requests.
	mutable	BLocker				lock;
			BString				apiKey;
			bigtime_t			timeout = 20000000;		// 20 s
};


// Access to the data of the public classes, for the sources of the library
// and its tests.
class Private {
public:
	static	ErrorDetails::Data&	Of(ErrorDetails& details)
									{ return *details.fData; }
	static	const Filter::Data&	Of(const Filter& filter)
									{ return *filter.fData; }
	static	const MappingJob::Data& Of(const MappingJob& job)
									{ return *job.fData; }
	static	MappingResult::Data& Of(MappingResult& result)
									{ return *result.fData; }
	static	SearchResult::Data&	Of(SearchResult& result)
									{ return *result.fData; }
	static	Client::Data&		Of(const Client& client)
									{ return *client.fData; }
};


// Json.cpp: request bodies and answers.

// The request bodies, written by BJsonTextWriter.
status_t	MappingBody(const MappingJob* jobs, int32 count, BString& json);
// query nullptr: no "query" member (filter endpoint).
status_t	SearchBody(const char* query, const Filter* filter,
				const char* start, BString& json);

// Item index of an array of BJson: its items are "0", "1"…
bool		FindItem(const BMessage& array, int32 index, BMessage& item);
// The listings of a "data" array (a BMessage of BJson).
void		ReadListings(const BMessage& data, std::vector<Listing>& listings);
// The answer of /v3/mapping: one result per job.
status_t	ReadMapping(const BMessage& json, MappingResult* results,
				int32 count);
// The answer of /v3/search or /v3/filter.
status_t	ReadSearch(const BMessage& json, SearchResult& result);
// The answer of /v3/mapping/values: {"values": [...]}.
status_t	ReadValues(const BMessage& json, BStringList& values);
// The number of terms of a query (words separated by spaces).
int32		CountTerms(const char* query);


// Http.cpp: one request to OpenFIGI; the answer, parsed by BJson, in json.
// body nullptr: GET, else POST of JSON. details may be nullptr.
status_t	Request(const char* path, const BString* body, const BString& apiKey,
				bigtime_t timeout, BMessage& json, ErrorDetails* details);

void		SetDetails(ErrorDetails* details, int32 httpStatus,
				int32 retryAfter, const char* message);


}	// namespace OpenFigi


#endif	// _OPENFIGI_PRIVATE_H
