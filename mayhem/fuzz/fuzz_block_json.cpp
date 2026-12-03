// JSON block parsing, the input of the RPC "process", "block_hash", "sign" and "block_info"-style
// actions and of websocket/IPC clients: property_tree JSON -> nano::deserialize_block_json.
#include <nano/lib/blocks.hpp>

#include <boost/property_tree/json_parser.hpp>

#include <cstdint>
#include <sstream>
#include <string>

extern "C" int LLVMFuzzerTestOneInput (uint8_t const * data, size_t size)
{
	boost::property_tree::ptree tree;
	try
	{
		std::stringstream ss{ std::string (reinterpret_cast<char const *> (data), size) };
		boost::property_tree::read_json (ss, tree);
	}
	catch (boost::property_tree::ptree_error const &)
	{
		return -1; // not JSON: property_tree's own parser rejected it
	}
	auto block = nano::deserialize_block_json (tree);
	if (block != nullptr)
	{
		(void)block->hash ();
		std::string json;
		block->serialize_json (json);
	}
	return 0;
}
