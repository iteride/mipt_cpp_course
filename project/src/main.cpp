#include <cstdio>
#include <exception>
#include <print>
#include <string>

#include "agent.h"
#include "copy_stats.h"
#include "edr_handle.h"
#include "field_traits.h"
#include "file_source.h"
#include "os_handle.h"
#include "os_source.h"

using namespace nano_edr;

struct options {
    size_t context_size = 2;
    std::string path = "";
    std::string out = "";
    bool quiet = false;
    bool file = false;
    bool copies = false;
    bool dry_run = false;
};

int main(int argc, char** argv) {
    options option;
    std::string args = "";
    if (argc < 2) {
        std::print(stderr, "использование: nano-edr <журнал.log>\n");
        return 2;
    }
    for (int i = 1; i < argc; ++i) {
        args = std::string(argv[i]);
        if (args == "--quiet") {
            option.quiet = true;
            continue;
        }
        if (args == "--copies") {
            option.copies = true;
            continue;
        }
        if (args == "--dry-run") {
            option.dry_run = true;
            continue;
        }
        if (args == "--file") {
            option.file = true;
            if (i + 1 < argc) {
                if (option.path.empty()) {
                    option.path = argv[i + 1];
                } else {
                    std::print(stderr, "Double path\n");
                    return 2;
                }
            } else {
                std::print(stderr, "There is no path after --file.\n");
                return 2;
            }
            i++;
            continue;
        }
        if (args == "--out") {
            if (i + 1 < argc) {
                option.out = argv[i + 1];
            } else {
                std::print(stderr, "There is no path after --out.\n");
                return 2;
            }
            i++;
            continue;
        }
        if (args.starts_with("--")) {
            std::print(stderr, "Invalid argument\n");
            return 2;
        }
        if (option.path.empty()) {
            option.path = args;
        } else {
            std::print(stderr, "Double path\n");
            return 2;
        }
    }
    try {
        std::unique_ptr<IEventSource> source;
        EdrHandle edr(option.path);
        const std::string text = edr.Config("dedup_period_ms", "10000");
        uint64_t dedup_period_ms = 0;
        if (!FieldTraits<uint64_t>::Parse(text, &dedup_period_ms)) {
            std::print(stderr, "[WARN] dedup_period_ms не разбирается: {}\n", text);
            dedup_period_ms = 10000;
        }
        Agent agent{option.quiet, option.context_size, dedup_period_ms};

        FanOutSink targets;
        targets.Add(ConsoleSink());
        if (!option.out.empty()) {
            targets.Add(FileSink(option.out));
        }
        targets.Add(EdrSink(&edr));
        agent.Subscribe(std::move(targets));

        if (!option.file) {
            auto handle_res = OsHandle::Open(option.path);
            if (!handle_res) {
                std::print(stderr, "{}\n", handle_res.error().Message());
                return 1;
            }
            source = std::make_unique<OsSource>(std::move(handle_res.value()));
        } else {
            source = std::make_unique<FileSource>(option.path);
        }

        agent.EnableResponse(source->os(), option.dry_run,
                             edr.Config("quarantine_dir", "C:\\quarantine"));
        source->Run(&agent);
        if (edr.Flush() != EDR_OK) {
            std::print(stderr, "[WARN] детекты не отправлены\n");
        }
        agent.PrintSummary();
        if (option.copies) {
            std::print("[COPY] строк события скопировано {}, перемещено {}\n", copy_stats().event_strings_copied, copy_stats().event_strings_moved);
            std::print("[COPY] записей WindowEntry скопировано {}, перемещено {}\n", copy_stats().window_copied, copy_stats().window_moved);
            std::print("[COPY] событий скопировано в детекты {}\n", copy_stats().evidence_copied);
            std::print("[COPY] копий всего {}\n", copy_stats().total());
        }
    } catch (const std::exception& e) {
        std::print(stderr, "{}\n", e.what());
        return 1;
    }
    return 0;
}