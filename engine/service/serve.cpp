#include "engine/service/serve.hpp"

#include <fcntl.h>
#include <grpcpp/grpcpp.h>
#include <poll.h>
#include <sys/file.h>
#include <sys/stat.h>

#include <cstdlib>
#include <iostream>

#include "engine/process/end_signal.hpp"
#include "engine/service/service.hpp"

namespace fs = std::filesystem;

namespace matrix::engine {
namespace {

double number_from(const char* name, double standard) {
    const char* text = std::getenv(name);
    return text != nullptr && *text != '\0' ? std::strtod(text, nullptr) : standard;
}

/// False when another engine has this address. The system frees it when an engine ends in any way.
bool take_address(const fs::path& address) {
    const auto file = fs::path(address).replace_extension(".lock");
    const int lock = ::open(file.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0600);  // open until the end
    return lock >= 0 && ::flock(lock, LOCK_EX | LOCK_NB) == 0;
}

void wait_for_end(const Service& service, int asked_to_end) {
    const std::chrono::duration<double> idle(number_from("MATRIX_ENGINE_IDLE_S", 600.0));
    pollfd asked{asked_to_end, POLLIN, 0};
    while (::poll(&asked, 1, 500) <= 0 && !service.is_idle_for(idle)) {
    }
}

}  // namespace

int serve(const fs::path& address) {
    ::umask(0077);
    const int asked_to_end = catch_end_signals();
    if (!take_address(address)) return 0;  // another one was faster
    std::error_code ignored;
    fs::remove(address, ignored);  // of an engine that crashed

    Service service(static_cast<int>(number_from("MATRIX_ENGINE_RUNS", 1.0)));
    grpc::ServerBuilder builder;
    builder.AddListeningPort("unix:" + address.string(), grpc::InsecureServerCredentials());
    builder.SetMaxReceiveMessageSize(64 << 20);
    builder.RegisterService(&service);
    const auto server = builder.BuildAndStart();
    if (!server) {
        std::cerr << "The engine cannot listen on " << address.string() << "\n";
        return 1;
    }
    wait_for_end(service, asked_to_end);
    server->Shutdown(std::chrono::system_clock::now() + std::chrono::seconds(1));
    service.end_runs();
    fs::remove(address, ignored);
    return 0;
}

}  // namespace matrix::engine
