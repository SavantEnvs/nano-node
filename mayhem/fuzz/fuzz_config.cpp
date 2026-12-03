// TOML configuration parsing, as nano_node reads config-node.toml / config-rpc.toml (and --config
// key=value overrides, which go through the same parser): cpptoml via nano::tomlconfig::read, then
// nano::daemon_config::deserialize_toml (node, websocket, ipc, lmdb, rocksdb, bootstrap, ... sub-configs)
// and nano::rpc_config::deserialize_toml.
#include <nano/lib/rpcconfig.hpp>
#include <nano/lib/tomlconfig.hpp>
#include <nano/node/daemonconfig.hpp>
#include <nano/secure/network_params.hpp>

#include <nano/lib/logging.hpp>

#include <cstdint>
#include <filesystem>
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
	std::stringstream ss{ std::string (reinterpret_cast<char const *> (data), size) };
	nano::tomlconfig toml;
	if (toml.read (ss))
	{
		return 0;
	}
	{
		nano::daemon_config config{ std::filesystem::path{ "." }, nano::dev::network_params };
		(void)config.deserialize_toml (toml);
	}
	{
		nano::rpc_config config{ nano::dev::network_params.network };
		(void)config.deserialize_toml (toml);
	}
	return 0;
}
