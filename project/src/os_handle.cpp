#include "os_handle.h"

#include <os.h>

#include <stdexcept>

namespace nano_edr {

OsHandle::OsHandle(OsHandle&& other) noexcept : handle_(other.handle_) {
    other.handle_ = nullptr;
}
OsHandle& OsHandle::operator=(OsHandle&& other) noexcept {
    if (this != &other) {
        os_free(handle_);
        handle_ = other.handle_;
        other.handle_ = nullptr;
    }
    return *this;
}

OsHandle::~OsHandle() {
    os_free(this->handle_);
}

[[nodiscard]] std::expected<void, OsError> OsHandle::Subscribe(os_event_cb callback, void* context) {
    const os_status status = os_event_subscribe(handle_, callback, context);

    if (status != OS_OK) {
        return std::unexpected(MakeOsError(status, "os_subscribe"));
    }

    return {};
}

// Запуск доставки. Бросает std::runtime_error при отказе.
[[nodiscard]] std::expected<void, OsError> OsHandle::Start() {
    const os_status status = os_start(this->handle_);
    if (status != OS_OK) {
        return std::unexpected(MakeOsError(status, "os_start"));
    }

    return {};
}

// Ожидание событий. Возвращает код: OS_TIMEOUT означает «истёк бюджет
// модельного времени, событий пока нет» — это тик агента, а не ошибка.
// OS_OK означает, что поток кончился. Остальные коды — ошибки, например
// OS_IO_ERROR на испорченном журнале; что с ними делать, решает
// вызывающий. Не бросает.
[[nodiscard]] std::expected<WaitOutcome, OsError> OsHandle::Wait(uint32_t timeout_ms) {
    const os_status status = os_wait(this->handle_, timeout_ms);
    if (status == OS_TIMEOUT) {
        return WaitOutcome::kTimeout;
    }
    if (status == OS_OK || status == OS_STOPPED) {
        return WaitOutcome::kFinished;
    }
    return std::unexpected(MakeOsError(status, "os_wait"));
}

// Остановка доставки. Звать можно всегда, в том числе повторно и после
// конца потока. Не бросает.
void OsHandle::Stop() {
    os_stop(this->handle_);
}

[[nodiscard]] std::expected<void, OsError> OsHandle::Kill(uint32_t pid, uint64_t expected_start_time) {
    os_status status = os_process_kill(handle_, pid, expected_start_time);
    if (status != OS_OK) {
        return std::unexpected(MakeOsError(status, "os_process_kill(" + std::to_string(pid) + ")"));
    }
    return {};
}

[[nodiscard]] std::expected<void, OsError> OsHandle::MoveFile(const std::string& from, const std::string& to) {
    os_status status = os_file_move(handle_, from.c_str(), to.c_str());
    if (status != OS_OK) {
        return std::unexpected(MakeOsError(status, "os_file_move(" + from + ", " + to + ")"));
    }
    return {};
}

[[nodiscard]] std::expected<void, OsError> OsHandle::DeleteFile(const std::string& path) {
    os_status status = os_file_delete(handle_, path.c_str());
    if (status != OS_OK) {
        return std::unexpected(MakeOsError(status, "os_file_delete(" + path + ")"));
    }
    return {};
}

[[nodiscard]] std::expected<ProcessInfo, OsError> OsHandle::QueryProcess(
    uint32_t pid) {
    os_process_info out{};
    os_status status = os_process_get_info(handle_, pid, &out);
    if (status != OS_OK) {
        std::string context = "os_process_get_info(" + std::to_string(pid) + ")";
        return std::unexpected(MakeOsError(status, context));
    }

    ProcessInfo result;
    result.pid = out.pid;
    result.ppid = out.ppid;
    result.start_time = out.start_time;
    result.image = out.image;
    result.cmdline = out.cmdline;
    result.user = out.user;

    return result;
}

[[nodiscard]] std::expected<OsHandle, OsError> OsHandle::Open(
    const std::string& config_path) {
    os_handle* raw_handle = nullptr;
    os_status status = os_init(config_path.c_str(), &raw_handle);
    if (status != OS_OK) {
        return std::unexpected(MakeOsError(status, "os_init(" + config_path + ")"));
    }

    return OsHandle{raw_handle};
}

}  // namespace nano_edr