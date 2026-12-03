// Port of upstream nano/fuzzer_test/fuzz_endpoint_parsing.cpp: <nano/node/common.hpp> is gone
// upstream; parse_endpoint/parse_tcp_endpoint now live in nano/node/endpoint.hpp.
// Widened past upstream's three calls: the bare address/port parsers, and the checks the node runs on a
// parsed peer endpoint (network.cpp reserved_address on keepalive peers, tcp_channels/tcp_listener
// per-address and per-subnetwork limits, v6 mapping for telemetry/reachout), plus to_string.
#include <nano/node/endpoint.hpp>
#include <nano/node/transport/transport.hpp>

#include <boost/asio/ip/address.hpp>

#include <cstdint>
#include <sstream>
#include <string>

static void check_address (boost::asio::ip::address const & address)
{
	(void)nano::transport::is_ipv4_or_v4_mapped_address (address);
	(void)nano::transport::mapped_from_v4_or_v6 (address);
	auto subnet = nano::transport::map_address_to_subnetwork (address);
	auto limit = nano::transport::ipv4_address_or_ipv6_subnet (address);
	(void)nano::transport::is_same_subnetwork (address, subnet);
	(void)nano::transport::is_same_ip (address, limit);
	// The node only hashes v6/v4-mapped addresses (callers map first; ip_address_hash_raw asserts is_v6)
	(void)nano::ip_address_hash_raw (nano::transport::mapped_from_v4_or_v6 (address));
	(void)address.to_string ();
}

static void check_endpoint (nano::endpoint const & endpoint)
{
	// reserved_address and endpoint_hash_raw assert is_v6: the node maps peers to v6 before calling them
	auto v6 = nano::transport::map_endpoint_to_v6 (endpoint);
	(void)nano::transport::reserved_address (v6, false);
	(void)nano::transport::reserved_address (v6, true);
	(void)nano::transport::map_endpoint_to_tcp (v6);
	(void)nano::endpoint_hash_raw (v6);
	check_address (endpoint.address ());
	std::ostringstream os;
	os << endpoint;
}

/** Fuzz endpoint parsing (peers from config/CLI/RPC "keepalive", "work_peer_add", ...) */
void fuzz_endpoint_parsing (uint8_t const * Data, size_t Size)
{
	auto data (std::string (reinterpret_cast<char const *> (Data), Size));
	nano::endpoint endpoint;
	if (!nano::parse_endpoint (data, endpoint))
	{
		check_endpoint (endpoint);
	}
	nano::tcp_endpoint tcp_endpoint;
	if (!nano::parse_tcp_endpoint (data, tcp_endpoint))
	{
		check_endpoint (nano::transport::map_tcp_to_endpoint (tcp_endpoint));
	}
	boost::asio::ip::address address;
	uint16_t port;
	nano::parse_address_port (data, address, port);
	if (!nano::parse_address (data, address))
	{
		check_address (address);
	}
	(void)nano::parse_port (data, port);
}

extern "C" int LLVMFuzzerTestOneInput (uint8_t const * Data, size_t Size)
{
	fuzz_endpoint_parsing (Data, Size);
	return 0;
}
