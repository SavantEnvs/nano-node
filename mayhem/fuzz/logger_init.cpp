// LLVMFuzzerInitialize for the harnesses that do not define their own (fuzz_config and
// fuzz_telemetry_json do): nano::logger must be initialized once per process, as nano_node does at
// startup. Without it, a failed debug_assert (nano/lib/assert.cpp assert_internal -> default_logger())
// throws "logging should be initialized before creating a logger" and dies in std::terminate instead of
// reaching the assert's abort(). The dummy logger discards everything, so no state carries between
// inputs. Linked by mayhem/targets_body.cmake so upstream's fuzz_messages.cpp stays unedited.
#include <nano/lib/logging.hpp>

extern "C" int LLVMFuzzerInitialize (int *, char ***)
{
	nano::logger::initialize_dummy ();
	return 0;
}
