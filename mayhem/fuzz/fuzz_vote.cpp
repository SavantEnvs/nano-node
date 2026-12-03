// Vote deserialization as done for confirm_ack payloads: the uncounted form (reads hashes to the end
// of the stream) and the counted form used when several votes share one stream (count = first byte).
#include <nano/lib/stream.hpp>
#include <nano/secure/vote.hpp>

#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput (uint8_t const * data, size_t size)
{
	{
		nano::bufferstream stream{ data, size };
		nano::vote vote;
		if (!vote.deserialize (stream))
		{
			(void)vote.hash ();
			(void)vote.full_hash ();
			(void)vote.validate ();
			(void)vote.to_json ();
		}
	}
	if (size > 0)
	{
		nano::bufferstream stream{ data + 1, size - 1 };
		nano::vote vote;
		if (!vote.deserialize (stream, data[0]))
		{
			(void)vote.hash ();
			(void)vote.validate ();
		}
	}
	return 0;
}
