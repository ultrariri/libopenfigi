/*
 * Copyright 2026, Thierry Leroux (ultrabill) <dev@ultrabill.net>.
 * Distributed under the terms of the MIT License.
 */


// The value classes: ErrorDetails, Filter, Listing, MappingJob,
// MappingResult and SearchResult.


#include "Private.h"

#include <math.h>


namespace OpenFigi {


const double kUnbounded = NAN;

const char* const kIdIsin = "ID_ISIN";
const char* const kIdCusip = "ID_CUSIP";
const char* const kIdSedol = "ID_SEDOL";
const char* const kIdTicker = "TICKER";
const char* const kIdBaseTicker = "BASE_TICKER";
const char* const kIdExchangeSymbol = "ID_EXCH_SYMBOL";
const char* const kIdFigi = "ID_BB_GLOBAL";
const char* const kIdCompositeFigi = "COMPOSITE_ID_BB_GLOBAL";
const char* const kIdShareClassFigi = "ID_BB_GLOBAL_SHARE_CLASS_LEVEL";


// #pragma mark - Range


Range::Range()
	:
	from(NAN),
	to(NAN)
{
}


bool
Range::IsSet() const
{
	return !isnan(from) || !isnan(to);
}


bool
DateRange::IsSet() const
{
	return !from.IsEmpty() || !to.IsEmpty();
}


// #pragma mark - ErrorDetails


ErrorDetails::ErrorDetails()
	:
	fData(new Data)
{
}


ErrorDetails::ErrorDetails(const ErrorDetails& other)
	:
	fData(new Data(*other.fData))
{
}


ErrorDetails::~ErrorDetails()
{
	delete fData;
}


ErrorDetails&
ErrorDetails::operator=(const ErrorDetails& other)
{
	if (this != &other)
		*fData = *other.fData;
	return *this;
}


void
ErrorDetails::Clear()
{
	*fData = Data();
}


int32
ErrorDetails::HttpStatus() const
{
	return fData->httpStatus;
}


int32
ErrorDetails::RetryAfter() const
{
	return fData->retryAfter;
}


const char*
ErrorDetails::Message() const
{
	return fData->message.String();
}


void
SetDetails(ErrorDetails* details, int32 httpStatus, int32 retryAfter,
	const char* message)
{
	if (details == nullptr)
		return;
	auto& data = Private::Of(*details);
	data.httpStatus = httpStatus;
	data.retryAfter = retryAfter;
	data.message = message != nullptr ? message : "";
}


// #pragma mark - Filter


Filter::Filter()
	:
	fData(new Data)
{
}


Filter::Filter(const Filter& other)
	:
	fData(new Data(*other.fData))
{
}


Filter::~Filter()
{
	delete fData;
}


Filter&
Filter::operator=(const Filter& other)
{
	if (this != &other)
		*fData = *other.fData;
	return *this;
}


bool
Filter::IsEmpty() const
{
	const Data& data = *fData;
	return data.exchangeCode.IsEmpty() && data.micCode.IsEmpty()
		&& data.currency.IsEmpty() && data.marketSector.IsEmpty()
		&& data.securityType.IsEmpty() && data.securityType2.IsEmpty()
		&& data.stateCode.IsEmpty() && data.optionType.IsEmpty()
		&& !data.includeUnlisted && !data.strike.IsSet()
		&& !data.contractSize.IsSet() && !data.coupon.IsSet()
		&& !data.expiration.IsSet() && !data.maturity.IsSet();
}


void
Filter::Clear()
{
	*fData = Data();
}


static BString
Text(const char* text)
{
	return BString(text != nullptr ? text : "");
}


void
Filter::SetExchangeCode(const char* code)
{
	fData->exchangeCode = Text(code);
}


void
Filter::SetMicCode(const char* code)
{
	fData->micCode = Text(code);
}


void
Filter::SetCurrency(const char* currency)
{
	fData->currency = Text(currency);
}


void
Filter::SetMarketSector(const char* sector)
{
	fData->marketSector = Text(sector);
}


void
Filter::SetSecurityType(const char* type)
{
	fData->securityType = Text(type);
}


void
Filter::SetSecurityType2(const char* type)
{
	fData->securityType2 = Text(type);
}


void
Filter::SetStateCode(const char* code)
{
	fData->stateCode = Text(code);
}


void
Filter::SetOptionType(const char* type)
{
	fData->optionType = Text(type);
}


void
Filter::SetIncludeUnlistedEquities(bool include)
{
	fData->includeUnlisted = include;
}


void
Filter::SetStrike(double from, double to)
{
	fData->strike.from = from;
	fData->strike.to = to;
}


void
Filter::SetContractSize(double from, double to)
{
	fData->contractSize.from = from;
	fData->contractSize.to = to;
}


void
Filter::SetCoupon(double from, double to)
{
	fData->coupon.from = from;
	fData->coupon.to = to;
}


void
Filter::SetExpiration(const char* from, const char* to)
{
	fData->expiration.from = Text(from);
	fData->expiration.to = Text(to);
}


void
Filter::SetMaturity(const char* from, const char* to)
{
	fData->maturity.from = Text(from);
	fData->maturity.to = Text(to);
}


const char*
Filter::ExchangeCode() const
{
	return fData->exchangeCode.String();
}


const char*
Filter::MicCode() const
{
	return fData->micCode.String();
}


const char*
Filter::Currency() const
{
	return fData->currency.String();
}


const char*
Filter::MarketSector() const
{
	return fData->marketSector.String();
}


const char*
Filter::SecurityType() const
{
	return fData->securityType.String();
}


const char*
Filter::SecurityType2() const
{
	return fData->securityType2.String();
}


// #pragma mark - Listing


// Names of the fields, as in the API and in WriteTo() / ReadFrom().
static const char* kFigiField = "figi";
static const char* kNameField = "name";
static const char* kTickerField = "ticker";
static const char* kExchangeField = "exchCode";
static const char* kSectorField = "marketSector";
static const char* kTypeField = "securityType";
static const char* kType2Field = "securityType2";
static const char* kDescriptionField = "securityDescription";
static const char* kCompositeField = "compositeFIGI";
static const char* kShareClassField = "shareClassFIGI";
static const char* kMetadataField = "metadata";


Listing::Listing()
	:
	fData(new Data)
{
}


Listing::Listing(const Listing& other)
	:
	fData(new Data(*other.fData))
{
}


Listing::~Listing()
{
	delete fData;
}


Listing&
Listing::operator=(const Listing& other)
{
	if (this != &other)
		*fData = *other.fData;
	return *this;
}


const char*
Listing::Figi() const
{
	return fData->figi.String();
}


const char*
Listing::Name() const
{
	return fData->name.String();
}


const char*
Listing::Ticker() const
{
	return fData->ticker.String();
}


const char*
Listing::ExchangeCode() const
{
	return fData->exchangeCode.String();
}


const char*
Listing::MarketSector() const
{
	return fData->marketSector.String();
}


const char*
Listing::SecurityType() const
{
	return fData->securityType.String();
}


const char*
Listing::SecurityType2() const
{
	return fData->securityType2.String();
}


const char*
Listing::SecurityDescription() const
{
	return fData->securityDescription.String();
}


const char*
Listing::CompositeFigi() const
{
	return fData->compositeFigi.String();
}


const char*
Listing::ShareClassFigi() const
{
	return fData->shareClassFigi.String();
}


const char*
Listing::Metadata() const
{
	return fData->metadata.String();
}


status_t
Listing::WriteTo(BMessage& message) const
{
	const Data& data = *fData;
	status_t status = message.AddString(kFigiField, data.figi);
	if (status == B_OK)
		status = message.AddString(kNameField, data.name);
	if (status == B_OK)
		status = message.AddString(kTickerField, data.ticker);
	if (status == B_OK)
		status = message.AddString(kExchangeField, data.exchangeCode);
	if (status == B_OK)
		status = message.AddString(kSectorField, data.marketSector);
	if (status == B_OK)
		status = message.AddString(kTypeField, data.securityType);
	if (status == B_OK)
		status = message.AddString(kType2Field, data.securityType2);
	if (status == B_OK)
		status = message.AddString(kDescriptionField, data.securityDescription);
	if (status == B_OK)
		status = message.AddString(kCompositeField, data.compositeFigi);
	if (status == B_OK)
		status = message.AddString(kShareClassField, data.shareClassFigi);
	if (status == B_OK)
		status = message.AddString(kMetadataField, data.metadata);
	return status;
}


status_t
Listing::ReadFrom(const BMessage& message)
{
	// A listing without FIGI is not one.
	const char* figi;
	if (message.FindString(kFigiField, &figi) != B_OK || figi[0] == '\0')
		return B_BAD_DATA;

	Data& data = *fData;
	data.figi = figi;
	data.name = message.GetString(kNameField, "");
	data.ticker = message.GetString(kTickerField, "");
	data.exchangeCode = message.GetString(kExchangeField, "");
	data.marketSector = message.GetString(kSectorField, "");
	data.securityType = message.GetString(kTypeField, "");
	data.securityType2 = message.GetString(kType2Field, "");
	data.securityDescription = message.GetString(kDescriptionField, "");
	data.compositeFigi = message.GetString(kCompositeField, "");
	data.shareClassFigi = message.GetString(kShareClassField, "");
	data.metadata = message.GetString(kMetadataField, "");
	return B_OK;
}


// #pragma mark - MappingJob


MappingJob::MappingJob(const char* idType, const char* idValue,
	const Filter* filter)
	:
	fData(new Data)
{
	fData->idType = Text(idType);
	fData->idValue = Text(idValue);
	if (filter != nullptr)
		fData->filter = *filter;
}


MappingJob::MappingJob(const MappingJob& other)
	:
	fData(new Data(*other.fData))
{
}


MappingJob::~MappingJob()
{
	delete fData;
}


MappingJob&
MappingJob::operator=(const MappingJob& other)
{
	if (this != &other)
		*fData = *other.fData;
	return *this;
}


const char*
MappingJob::IdType() const
{
	return fData->idType.String();
}


const char*
MappingJob::IdValue() const
{
	return fData->idValue.String();
}


const Filter&
MappingJob::JobFilter() const
{
	return fData->filter;
}


// #pragma mark - MappingResult


MappingResult::MappingResult()
	:
	fData(new Data)
{
}


MappingResult::MappingResult(const MappingResult& other)
	:
	fData(new Data(*other.fData))
{
}


MappingResult::~MappingResult()
{
	delete fData;
}


MappingResult&
MappingResult::operator=(const MappingResult& other)
{
	if (this != &other)
		*fData = *other.fData;
	return *this;
}


status_t
MappingResult::Status() const
{
	return fData->status;
}


const char*
MappingResult::Message() const
{
	return fData->message.String();
}


int32
MappingResult::CountListings() const
{
	return (int32)fData->listings.size();
}


const Listing*
MappingResult::ListingAt(int32 index) const
{
	if (index < 0 || index >= CountListings())
		return nullptr;
	return &fData->listings[index];
}


// #pragma mark - SearchResult


SearchResult::SearchResult()
	:
	fData(new Data)
{
}


SearchResult::SearchResult(const SearchResult& other)
	:
	fData(new Data(*other.fData))
{
}


SearchResult::~SearchResult()
{
	delete fData;
}


SearchResult&
SearchResult::operator=(const SearchResult& other)
{
	if (this != &other)
		*fData = *other.fData;
	return *this;
}


int32
SearchResult::CountListings() const
{
	return (int32)fData->listings.size();
}


const Listing*
SearchResult::ListingAt(int32 index) const
{
	if (index < 0 || index >= CountListings())
		return nullptr;
	return &fData->listings[index];
}


const char*
SearchResult::Next() const
{
	return fData->next.String();
}


bool
SearchResult::HasNext() const
{
	return !fData->next.IsEmpty();
}


int64
SearchResult::Total() const
{
	return fData->total;
}


}	// namespace OpenFigi
