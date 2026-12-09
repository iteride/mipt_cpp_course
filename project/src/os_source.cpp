#include "os_source.h"

#include <print>
#include <stdexcept>
#include <utility>

#include "event.h"
#include "os_handle.h"

namespace nano_edr {

OsSource::OsSource(OsHandle handle) : handle_(std::move(handle)) {}

namespace {
Event ToEvent(const os_event* ev) {
    EventParts part;
    part.ts = std::to_string(ev->ts);
    if (ev->pid == 0) {
        part.pid = "";
    } else {
        part.pid = std::to_string(ev->pid);
    }
    if (ev->type == nullptr) {
        part.type = "";
    } else {
        part.type = ev->type;
    }
    for (size_t i = 0; i < ev->field_count; i++) {
        part.fields.push_back({ev->fields[i].key, ev->fields[i].value});
    }
    Event event(std::move(part));
    return event;
}
}  // namespace

void OsSource::Trampoline(const os_event* ev, void* ctx) noexcept {
    IEventHandler* handler = static_cast<IEventHandler*>(ctx);
    try {
        const Event event = ToEvent(ev);
        handler->HandleEvent(event);
    } catch (const std::exception& e) {
        handler->OnBroken();
        std::print(stderr, "exception in trampoline {}\n", e.what());
    } catch (...) {
        handler->OnBroken();
        std::print(stderr, "unknown exception in trampoline\n");
    }
}

void OsSource::Run(IEventHandler* handler) {
    auto sub_res = handle_.Subscribe(&OsSource::Trampoline, handler);
    if (!sub_res) {
        throw std::runtime_error(sub_res.error().Message());
    }

    auto start_res = handle_.Start();
    if (!start_res) {
        throw std::runtime_error(start_res.error().Message());
    }

    while (true) {
        auto wait_res = handle_.Wait(1000);
        if (!wait_res) {
            throw std::runtime_error(wait_res.error().Message());
        }

        if (wait_res.value() == WaitOutcome::kTimeout) {
            handler->OnTick();
        } else if (wait_res.value() == WaitOutcome::kFinished) {
            break;
        }
    }
}

}  // namespace nano_edr