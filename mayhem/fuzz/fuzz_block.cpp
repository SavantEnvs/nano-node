// Binary block deserialization (blocks arrive in publish / confirm_req / asc_pull messages and from
// bootstrap peers): nano::deserialize_block, then hash, re-serialize and JSON round trip.
#include <nano/lib/blocks.hpp>
#include <nano/lib/stream.hpp>

#include <boost/property_tree/json_parser.hpp>

#include <cstdint>
#include <sstream>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput (uint8_t const * data, size_t size)
{
	nano::bufferstream stream{ data, size };
	auto block = nano::deserialize_block (stream);
	if (block == nullptr)
	{
		return 0;
	}
	(void)block->hash ();
	(void)block->full_hash ();
	std::vector<uint8_t> bytes;
	{
		nano::vectorstream out{ bytes };
		nano::serialize_block (out, *block);
	}
	std::string json;
	block->serialize_json (json);
	try
	{
		std::stringstream ss{ json };
		boost::property_tree::ptree tree;
		boost::property_tree::read_json (ss, tree);
		(void)nano::deserialize_block_json (tree);
	}
	catch (std::exception const &)
	{
	}
	return 0;
}
