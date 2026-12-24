# libopenfigi

A C++ client of the [OpenFIGI API v3](https://www.openfigi.com/api/documentation)
for Haiku applications. OpenFIGI, run by Bloomberg, gives the FIGI (Financial
Instrument Global Identifier) of securities and their listings on each
exchange.

With libopenfigi, an application can:

- map identifiers (ISIN, CUSIP, ticker, FIGI…) to listings (`/v3/mapping`),
  several at once;
- search securities by key words (`/v3/search`), page by page;
- list securities matching filters (`/v3/filter`);
- read the values allowed for a filter (`/v3/mapping/values`);
- check and normalize an ISIN, without network.

Every filter of the API is available (exchange, MIC, currency, market sector,
security type, strike, expiration…). The library works with or without an
API key; the application provides the key.

- Version: 0.1.0 (the interface may still change before 1.0).
- Haiku: R1/beta6, x86_64 and x86 (secondary architecture of x86_gcc2).
- License: MIT (see [LICENSE](LICENSE)).

## Install

Packages, for x86_64 and x86_gcc2, from the repository
`https://hpkg.ultrabill.net/ultrabill/r1beta6/<architecture>/current`:

| Package | Contents |
|---|---|
| `libopenfigi` (`libopenfigi_x86`) | the library, `lib/libopenfigi.so.0` |
| `libopenfigi_devel` (`libopenfigi_x86_devel`) | the headers `develop/headers/openfigi/`, the link `develop/lib/libopenfigi.so` |

## Build from the sources

```
jam                  # objects/libopenfigi.so, the tests and the example
jam test             # the tests (no network needed)
jam package          # objects/libopenfigi-….hpkg and libopenfigi_devel-….hpkg
```

On Haiku x86 (gcc2h), build with the gcc of the secondary architecture:
`setarch x86 jam`.

The library uses private headers of Haiku, installed by `haiku_devel`
(see [Haiku APIs used](#haiku-apis-used)).

## Use it in an application

```cpp
#include <openfigi/Isin.h>
#include <openfigi/OpenFigi.h>
```

Link with `-lopenfigi`. In a Jamfile, add `openfigi` to the libraries; in
a makefile-engine `Makefile`, `LIBS = openfigi`. On x86, the headers are in
`develop/headers/x86/openfigi` and the library in `develop/lib/x86`: the gcc
of `setarch x86` finds them.

In the `PackageInfo` of the application:

```
requires {
	lib:libopenfigi >= 0.1.0
}
```

(`lib:libopenfigi_x86` for the x86 package.)

### Map an ISIN

```cpp
OpenFigi::Client client;		// no key: the lower limits of OpenFIGI
OpenFigi::MappingResult result;
OpenFigi::ErrorDetails details;

status_t status = client.MapIsin("FR0000120271", result, nullptr, &details);
if (status == B_OK) {
	for (int32 i = 0; i < result.CountListings(); i++) {
		const OpenFigi::Listing* listing = result.ListingAt(i);
		printf("%s %s %s\n", listing->Ticker(), listing->ExchangeCode(),
			listing->Name());
	}
} else if (status == OpenFigi::kErrorRateLimited)
	printf("try again in %d s\n", (int)details.RetryAfter());
```

Every request is **blocking**: in an application, call it from a thread of
its own, or use the asynchronous methods below. Never call it from the
thread of a window.

### Search with filters, page by page

```cpp
OpenFigi::Filter filter;
filter.SetExchangeCode("FP");			// Euronext Paris
filter.SetMarketSector("Equity");
filter.SetSecurityType2("Common Stock");

OpenFigi::SearchResult page;
BString start;
do {
	status_t status = client.Search("totalenergies", page, &filter,
		start.IsEmpty() ? nullptr : start.String());
	if (status != B_OK)
		break;
	// … page.CountListings(), page.ListingAt(i)
	start = page.Next();
} while (page.HasNext());
```

A search page has at most 100 listings; OpenFIGI gives at most 15,000
results (150 pages). Mind the rate limits: 5 searches a minute without key.

### Several identifiers in one request

```cpp
OpenFigi::MappingJob jobs[] = {
	OpenFigi::MappingJob(OpenFigi::kIdIsin, "FR0000120271"),
	OpenFigi::MappingJob(OpenFigi::kIdTicker, "TTE", &filter)
};
OpenFigi::MappingResult results[2];
status_t status = client.Map(jobs, 2, results);
// status: the request; results[i].Status(): each job
```

At most `client.MaxJobsPerRequest()` jobs: 10 without key, 100 with one.

### Asynchronous requests

`StartMap()` and `StartSearch()` run the request in a new thread, then send
a copy of the given reply message, completed with the result, to a
`BMessenger`. Put in the reply message what the application needs to
recognize the answer (its `what`, a request number…).

```cpp
static const uint32 kMsgFigiAnswer = 'fiAn';

BMessage reply(kMsgFigiAnswer);
reply.AddString("query", isin);
OpenFigi::MappingJob job(OpenFigi::kIdIsin, isin);
client.StartMap(job, BMessenger(this), reply);

// In MessageReceived():
case kMsgFigiAnswer:
{
	status_t status = message->GetInt32("status", B_ERROR);
	BMessage item;
	for (int32 i = 0; message->FindMessage("listing", i, &item) == B_OK; i++) {
		OpenFigi::Listing listing;
		if (listing.ReadFrom(item) == B_OK)
			…
	}
	break;
}
```

#### Reply messages

The fields added to the reply message:

| Field | Type | Present | Contents |
|---|---|---|---|
| `status` | int32 | always | `B_OK` or the error (see [Status codes](#status-codes)); for a mapping, the status of the job |
| `listing` | BMessage, repeated | with listings | one listing, fields as in the API (`Listing::WriteTo()`) |
| `next` | string | search, more pages | token of the next page |
| `message` | string | if OpenFIGI or the network said why | English text, for logs |
| `httpStatus` | int32 | HTTP error | the HTTP status |
| `retryAfter` | int32 | HTTP 429 | seconds to wait |

The fields of a `listing` message: `figi`, `name`, `ticker`, `exchCode`,
`marketSector`, `securityType`, `securityType2`, `securityDescription`,
`compositeFIGI`, `shareClassFIGI`, `metadata` (strings, empty when OpenFIGI
leaves them out).

If the target is gone when the answer comes (window closed), the answer is
dropped.

## The API key

The key is optional. The application decides where it is kept (its
settings, the keystore…) and gives it with `Client::SetApiKey()` or the
constructor; the library keeps it in memory only, sends it in the header
`X-OPENFIGI-APIKEY`, and never writes it anywhere.

Limits of OpenFIGI (2026):

| | Without key | With key |
|---|---|---|
| Mapping requests | 25 a minute | 250 a minute |
| Jobs per mapping request | 10 | 100 |
| Search and filter requests | 5 a minute | 20 a minute |

`Client::MaxJobsPerRequest()`, `MappingRequestsPerMinute()` and
`SearchRequestsPerMinute()` give them for the current key. The library does
not wait by itself: on HTTP 429 it returns `kErrorRateLimited` and
`ErrorDetails::RetryAfter()`.

## Status codes

The library returns status codes, never translated text: the application
writes its own messages, in its own language.

| Code | Meaning |
|---|---|
| `B_OK` | success |
| `B_BAD_VALUE` | invalid argument: ISIN, empty query, more than 12 terms… (checked before any request) |
| `B_ENTRY_NOT_FOUND` | no security for this identifier |
| `B_ERROR` | (a mapping job) OpenFIGI refused the job: see `MappingResult::Message()` |
| `B_BAD_DATA` | the answer of OpenFIGI could not be read |
| `B_NO_MEMORY` | out of memory |
| `OpenFigi::kErrorInvalidKey` | HTTP 401: the API key was refused |
| `OpenFigi::kErrorRateLimited` | HTTP 429: too many requests; `RetryAfter()` |
| `OpenFigi::kErrorTooManyJobs` | HTTP 413, or more jobs than `MaxJobsPerRequest()` |
| `OpenFigi::kErrorHttp` | another HTTP error; `ErrorDetails::HttpStatus()` |
| `OpenFigi::kErrorUnreachable` | OpenFIGI could not be reached (network, timeout, TLS) |

`OpenFigi::ErrorString()` gives an English description, for logs.

## Threads

- A `Client` may be used by several threads at once; its copies are
  independent.
- The value classes (`Filter`, `Listing`, `MappingJob`, `MappingResult`,
  `SearchResult`, `ErrorDetails`) are not shared between threads: copy them.
- All the requests of a program share one `BHttpSession`, created at the
  first request and never destroyed: destroying a session just after a
  request can crash or block on Haiku R1/beta6. The system frees it at the
  end of the program.
- A request lasts at most `Client::Timeout()` (20 s by default).

## Haiku APIs used

The library relies on the system only:

- HTTP: `BHttpSession`, `BHttpRequest` (namespace `BPrivate::Network`), in
  the static `libnetservices2.a`;
- JSON: `BJson` (reading) and `BJsonTextWriter` (writing), in the static
  `libshared.a`;
- `libbnetapi` and `libbe`.

These APIs are **private**: Haiku may change them. Their headers have not
changed between R1/beta4 and R1/beta6. Because the static libraries are
linked inside `libopenfigi.so`, applications need none of these private
headers. The binary interface of the library is kept stable by the "pimpl"
idiom: each public class holds only a pointer to its data.

## Example

`examples/FigiLookup.cpp` builds `objects/figi-lookup`:

```
LIBRARY_PATH="$PWD/objects:%A/lib:/boot/home/config/non-packaged/lib:/boot/home/config/lib:/boot/system/non-packaged/lib:/boot/system/lib" \
	objects/figi-lookup FR0000120271
objects/figi-lookup -s totalenergies -x FP
```

The key, optional, is read from the environment variable `OPENFIGI_API_KEY`
(the example's choice; an application keeps it in its settings).

## Not affiliated

OpenFIGI is a service of Bloomberg; this library is not affiliated with
Bloomberg or the Object Management Group. Using the API is subject to the
terms of service of OpenFIGI.
