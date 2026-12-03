// Telemetry JSON parsing (nano::messages::telemetry_data::deserialize_json, used for the RPC "telemetry" action
// and for telemetry handed around as JSON): jsonconfig read, then field/account/signature decoding.
#include <nano/lib/jsonconfig.hpp>
#include <nano/messages/telemetry.hpp>

#include <nano/lib/logging.hpp>

#include <cstdint>
#include <sstream>
#include <string>

// The parsers log through nano::logger, which must be initialized once per process (as nano_node does
// at startup); the dummy logger discards everything, so no state carries between inputs.
extern "C" int LLVMFuzzerInitialize (int *, char ***)
{
	nano::logger::initialize_dummy ();
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput (uint8_t const * data, size_t size)
{
	if (size < 1)
	{
		return -1;
	}
	bool const ignore_identification = data[0] & 1;
	try
	{
		std::stringstream ss{ std::string (reinterpret_cast<char const *> (data + 1), size - 1) };
		nano::jsonconfig json;
		json.read (ss);
		nano::messages::telemetry_data telemetry;
		if (!telemetry.deserialize_json (json, ignore_identification))
		{
			(void)telemetry.validate_signature ();
		}
	}
	catch (boost::property_tree::ptree_error const &)
	{
	}
	return 0;
}
