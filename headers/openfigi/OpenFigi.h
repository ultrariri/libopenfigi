/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */
#ifndef _OPENFIGI_OPENFIGI_H
#define _OPENFIGI_OPENFIGI_H


// libopenfigi: a client of the OpenFIGI API v3 (https://www.openfigi.com/api
// /documentation) for Haiku. It maps identifiers (ISIN, ticker…) to FIGIs
// and searches securities by key words, with the filters of the API.
//
// The API key is optional: without it, OpenFIGI applies lower limits. The
// application gives it (Client::SetApiKey()); the library never stores it.
//
// Every request is blocking: call it from a thread of its own, or use the
// Start…() methods, which run it in a new thread and send the result to a
// BMessenger. The library sends no translated text: it returns status codes
// (the constants below and the usual Haiku errors), and the application
// writes its own messages.
//
// See README.md for a guide and the list of the reply message fields.


#include <Message.h>
#include <Messenger.h>
#include <String.h>
#include <StringList.h>
#include <SupportDefs.h>


// Symbols of the library: the others are hidden (-fvisibility=hidden).
#ifndef OPENFIGI_EXPORT
#	define OPENFIGI_EXPORT __attribute__((visibility("default")))
#endif


namespace OpenFigi {


class Private;


// Version of the library, as in the package (libopenfigi 0.1.0).
static const int32 kVersionMajor = 0;
static const int32 kVersionMinor = 1;
static const int32 kVersionPatch = 0;


// Status codes of the library, besides B_OK and the usual Haiku errors:
//	B_BAD_VALUE			invalid argument (ISIN, empty query, too many terms…)
//	B_ENTRY_NOT_FOUND	no security for this identifier
//	B_BAD_DATA			the answer of OpenFIGI could not be read
//	B_NO_MEMORY			out of memory
static const status_t kErrorInvalidKey		= B_ERRORS_END + 0x0f16;
	// HTTP 401: OpenFIGI refused the API key
static const status_t kErrorRateLimited		= B_ERRORS_END + 0x0f17;
	// HTTP 429: too many requests; see ErrorDetails::RetryAfter()
static const status_t kErrorTooManyJobs		= B_ERRORS_END + 0x0f18;
	// HTTP 413: more mapping jobs than allowed in one request
static const status_t kErrorHttp			= B_ERRORS_END + 0x0f19;
	// another HTTP error; see ErrorDetails::HttpStatus()
static const status_t kErrorUnreachable		= B_ERRORS_END + 0x0f1a;
	// OpenFIGI could not be reached (network, timeout, TLS)

// An English description of a status code, for logs (not for the user).
OPENFIGI_EXPORT const char* ErrorString(status_t status);


// Unbounded end of a range filter (SetStrike(kUnbounded, 100.0)).
OPENFIGI_EXPORT extern const double kUnbounded;


// Identifier types of a mapping job (idType of the API), the most used;
// GET /v3/mapping/values/idType gives them all (Client::MappingValues()).
OPENFIGI_EXPORT extern const char* const kIdIsin;				// ID_ISIN
OPENFIGI_EXPORT extern const char* const kIdCusip;				// ID_CUSIP
OPENFIGI_EXPORT extern const char* const kIdSedol;				// ID_SEDOL
OPENFIGI_EXPORT extern const char* const kIdTicker;				// TICKER
OPENFIGI_EXPORT extern const char* const kIdBaseTicker;			// BASE_TICKER
OPENFIGI_EXPORT extern const char* const kIdExchangeSymbol;		// ID_EXCH_SYMBOL
OPENFIGI_EXPORT extern const char* const kIdFigi;				// ID_BB_GLOBAL
OPENFIGI_EXPORT extern const char* const kIdCompositeFigi;		// COMPOSITE_ID_BB_GLOBAL
OPENFIGI_EXPORT extern const char* const kIdShareClassFigi;		// ID_BB_GLOBAL_SHARE_CLASS_LEVEL


// Details of a failed request, when a method is given one.
class OPENFIGI_EXPORT ErrorDetails {
public:
								ErrorDetails();
								ErrorDetails(const ErrorDetails& other);
								~ErrorDetails();
			ErrorDetails&		operator=(const ErrorDetails& other);

			void				Clear();

			// HTTP status of the answer; 0 without answer.
			int32				HttpStatus() const;
			// Seconds to wait before the next request (HTTP 429); 0 if
			// OpenFIGI did not say.
			int32				RetryAfter() const;
			// Text of OpenFIGI ("error" or "warning" field), or of the
			// network layer; English, may be empty.
			const char*			Message() const;

private:
	friend class Private;
	class Data;
			Data*				fData;
};


// Optional filters of a mapping job or a search, as in the API. Unset
// filters are not sent. exchCode and micCode cannot be combined.
class OPENFIGI_EXPORT Filter {
public:
								Filter();
								Filter(const Filter& other);
								~Filter();
			Filter&				operator=(const Filter& other);

			bool				IsEmpty() const;
			void				Clear();

			// Empty or nullptr: unset.
			void				SetExchangeCode(const char* code);	// exchCode, "FP"
			void				SetMicCode(const char* code);		// micCode, "XPAR"
			void				SetCurrency(const char* currency);	// "EUR"
			void				SetMarketSector(const char* sector);
				// marketSecDes, "Equity"
			void				SetSecurityType(const char* type);
				// securityType, "Common Stock"
			void				SetSecurityType2(const char* type);
				// securityType2, "Common Stock", "Mutual Fund"…
			void				SetStateCode(const char* code);
			void				SetOptionType(const char* type);	// "Call", "Put"
			void				SetIncludeUnlistedEquities(bool include);

			// Ranges [from, to]; kUnbounded for an open end. Both ends
			// kUnbounded: unset.
			void				SetStrike(double from, double to);
			void				SetContractSize(double from, double to);
			void				SetCoupon(double from, double to);
			// Dates as "YYYY-MM-DD"; nullptr for an open end. The API wants
			// at most one year between the two ends.
			void				SetExpiration(const char* from, const char* to);
			void				SetMaturity(const char* from, const char* to);

			const char*			ExchangeCode() const;
			const char*			MicCode() const;
			const char*			Currency() const;
			const char*			MarketSector() const;
			const char*			SecurityType() const;
			const char*			SecurityType2() const;

private:
	friend class Private;
	class Data;
			Data*				fData;
};


// One security on one exchange, as OpenFIGI gives it. Fields that OpenFIGI
// leaves out are empty.
class OPENFIGI_EXPORT Listing {
public:
								Listing();
								Listing(const Listing& other);
								~Listing();
			Listing&			operator=(const Listing& other);

			const char*			Figi() const;
			const char*			Name() const;
			const char*			Ticker() const;
			const char*			ExchangeCode() const;		// exchCode, "FP"
			const char*			MarketSector() const;		// "Equity"
			const char*			SecurityType() const;		// "Common Stock"
			const char*			SecurityType2() const;
			const char*			SecurityDescription() const;
			const char*			CompositeFigi() const;
			const char*			ShareClassFigi() const;
			const char*			Metadata() const;
				// /v3/mapping/values: none; searches: rarely set

			// Field names in a message: those of the API ("figi", "name",
			// "ticker", "exchCode", "marketSector", "securityType",
			// "securityType2", "securityDescription", "compositeFIGI",
			// "shareClassFIGI", "metadata"), strings.
			status_t			WriteTo(BMessage& message) const;
			status_t			ReadFrom(const BMessage& message);

private:
	friend class Private;
	class Data;
			Data*				fData;
};


// One identifier to map, with its filters.
class OPENFIGI_EXPORT MappingJob {
public:
								MappingJob(const char* idType,
									const char* idValue,
									const Filter* filter = nullptr);
								MappingJob(const MappingJob& other);
								~MappingJob();
			MappingJob&			operator=(const MappingJob& other);

			const char*			IdType() const;
			const char*			IdValue() const;
			const Filter&		JobFilter() const;

private:
	friend class Private;
	class Data;
			Data*				fData;
};


// The answer to one mapping job.
class OPENFIGI_EXPORT MappingResult {
public:
								MappingResult();
								MappingResult(const MappingResult& other);
								~MappingResult();
			MappingResult&		operator=(const MappingResult& other);

			// B_OK with listings; B_ENTRY_NOT_FOUND (warning "No identifier
			// found."); B_ERROR for an "error" of the job (invalid idType…).
			status_t			Status() const;
			const char*			Message() const;
				// warning or error of OpenFIGI, English

			int32				CountListings() const;
			const Listing*		ListingAt(int32 index) const;

private:
	friend class Private;
	class Data;
			Data*				fData;
};


// One page of a search (at most 100 listings).
class OPENFIGI_EXPORT SearchResult {
public:
								SearchResult();
								SearchResult(const SearchResult& other);
								~SearchResult();
			SearchResult&		operator=(const SearchResult& other);

			int32				CountListings() const;
			const Listing*		ListingAt(int32 index) const;

			// Token of the next page, to give as start; empty on the last
			// page.
			const char*			Next() const;
			bool				HasNext() const;
			// Number of results of a filter request (Client::FilterSearch());
			// -1 for a search.
			int64				Total() const;

private:
	friend class Private;
	class Data;
			Data*				fData;
};


// The client. Copies are independent; one Client may be used by several
// threads at once.
class OPENFIGI_EXPORT Client {
public:
								Client();
	explicit					Client(const char* apiKey);
								Client(const Client& other);
								~Client();
			Client&				operator=(const Client& other);

			// Empty or nullptr: no key.
			void				SetApiKey(const char* apiKey);
			const char*			ApiKey() const;
			bool				HasApiKey() const;

			// Time allowed for one request (20 s by default).
			void				SetTimeout(bigtime_t timeout);
			bigtime_t			Timeout() const;

			// Limits of OpenFIGI for the current key (with / without).
			int32				MaxJobsPerRequest() const;		// 100 / 10
			int32				MappingRequestsPerMinute() const;	// 250 / 25
			int32				SearchRequestsPerMinute() const;	// 20 / 5

			// POST /v3/mapping: results[i] answers jobs[i]. count at most
			// MaxJobsPerRequest(). The return value is the status of the
			// request; each result has its own Status().
			status_t			Map(const MappingJob* jobs, int32 count,
									MappingResult* results,
									ErrorDetails* details = nullptr) const;
			status_t			Map(const MappingJob& job,
									MappingResult& result,
									ErrorDetails* details = nullptr) const;
			// One ISIN (normalized and checked, B_BAD_VALUE if invalid);
			// returns the status of the job: B_OK, B_ENTRY_NOT_FOUND…
			status_t			MapIsin(const char* isin, MappingResult& result,
									const Filter* filter = nullptr,
									ErrorDetails* details = nullptr) const;

			// POST /v3/search: key words (at most 12 terms). start: Next()
			// of the previous page, or nullptr.
			status_t			Search(const char* query, SearchResult& result,
									const Filter* filter = nullptr,
									const char* start = nullptr,
									ErrorDetails* details = nullptr) const;
			// POST /v3/filter: like Search(), the query may be empty; the
			// results are sorted by FIGI and Total() is set.
			status_t			FilterSearch(const char* query,
									SearchResult& result,
									const Filter* filter = nullptr,
									const char* start = nullptr,
									ErrorDetails* details = nullptr) const;

			// GET /v3/mapping/values/<key>: the values allowed for idType,
			// exchCode, micCode, currency, marketSecDes, securityType,
			// securityType2 or stateCode.
			status_t			MappingValues(const char* key,
									BStringList& values,
									ErrorDetails* details = nullptr) const;

			// Asynchronous versions: the request runs in a new thread, then
			// a copy of reply, completed with the result, is sent to target
			// (see README.md, "Reply messages"). B_OK if the thread started.
			status_t			StartMap(const MappingJob& job,
									const BMessenger& target,
									const BMessage& reply) const;
			status_t			StartSearch(const char* query,
									const Filter* filter, const char* start,
									const BMessenger& target,
									const BMessage& reply) const;

private:
	friend class Private;
	class Data;
			Data*				fData;
};


}	// namespace OpenFigi


#endif	// _OPENFIGI_OPENFIGI_H
