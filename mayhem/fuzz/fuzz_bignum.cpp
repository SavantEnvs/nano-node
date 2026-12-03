// Port of upstream nano/fuzzer_test/fuzz_bignum.cpp: its <nano/node/common.hpp> include no longer
// exists upstream; the parsers it fuzzes now live in nano/lib/numbers.hpp.
#include <nano/lib/numbers.hpp>

#include <cstdint>
#include <stdexcept>
#include <string>

/** Fuzz decimal, hex and account parsing */
void fuzz_bignum_parsers (uint8_t const * Data, size_t Size)
{
	try
	{
		auto data (std::string (reinterpret_cast<char const *> (Data), Size));
		nano::uint128_union u128;
		u128.decode_dec (data);
		u128.decode_hex (data);

		nano::uint256_union u256;
		u256.decode_dec (data);
		u256.decode_hex (data);

		nano::uint512_union u512;
		u512.decode_hex (data);

		nano::public_key pkey;
		pkey.decode_account (data);

		uint64_t out;
		nano::from_string_hex (data, out);
	}
	catch (std::out_of_range const &)
	{
	}
}

extern "C" int LLVMFuzzerTestOneInput (uint8_t const * Data, size_t Size)
{
	fuzz_bignum_parsers (Data, Size);
	return 0;
}
