#include "Monitor.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <thread>
#include <chrono>
#include <csignal>
#include <ctime>
#include <windows.h>

static volatile bool g_running = true;

static void onSignal(int) { g_running = false; }

static bool isRedirected() {
    // Skip cls when stdout is redirected to a file
    DWORD mode;
    return !GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode);
}

static void printSnapshot(const MonitorSnapshot& snap) {
    // Timestamp
    std::time_t now = std::time(nullptr);
    struct tm tmBuf{};
    localtime_s(&tmBuf, &now);
    char timeBuf[32];
    std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", &tmBuf);

    if (!isRedirected()) system("cls");
    std::cout << "=== S-Semi Data Monitor [" << timeBuf << "] ===\n";
    std::cout << "Ctrl+C to exit\n";
    std::cout << std::string(48, '-') << "\n\n";

    if (!snap.loaded) {
        std::cout << "(JSON files not found — waiting...)\n";
        return;
    }

    // Order status summary
    std::cout << "[Order Status]  total: " << snap.totalOrders << "\n";
    const std::pair<Model::OrderStatus, const char*> statuses[] = {
        { Model::OrderStatus::RESERVED,  "RESERVED " },
        { Model::OrderStatus::PRODUCING, "PRODUCING" },
        { Model::OrderStatus::CONFIRMED, "CONFIRMED" },
        { Model::OrderStatus::RELEASE,   "RELEASE  " },
        { Model::OrderStatus::REJECTED,  "REJECTED " },
    };
    for (const auto& [status, label] : statuses) {
        int cnt = snap.orderCounts.count(status) ? snap.orderCounts.at(status) : 0;
        std::cout << "  " << label << " : " << cnt << "\n";
    }

    // Sample stock
    std::cout << "\n[Sample Stock]\n";
    if (snap.samples.empty()) {
        std::cout << "  (no samples)\n";
    } else {
        std::cout << std::left
                  << "  " << std::setw(12) << "SampleID"
                  << std::setw(20) << "Name"
                  << "Stock\n";
        std::cout << "  " << std::string(38, '-') << "\n";
        for (const auto& s : snap.samples)
            std::cout << "  " << std::left
                      << std::setw(12) << s.sampleId
                      << std::setw(20) << s.name
                      << s.stock << "\n";
    }
    std::cout << "\n";
}

static void printUsage(const char* prog) {
    std::cerr << "Usage: " << prog
              << " --samples <samples.json> --orders <orders.json> [--interval <sec>]\n";
}

int main(int argc, char* argv[]) {
    std::string samplesPath = "samples.json";
    std::string ordersPath  = "orders.json";
    int intervalSec         = 3;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "--samples" || arg == "-s") && i + 1 < argc)
            samplesPath = argv[++i];
        else if ((arg == "--orders" || arg == "-o") && i + 1 < argc)
            ordersPath = argv[++i];
        else if ((arg == "--interval" || arg == "-n") && i + 1 < argc)
            intervalSec = std::stoi(argv[++i]);
        else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        }
    }

    std::signal(SIGINT, onSignal);

    Monitor monitor(samplesPath, ordersPath);

    while (g_running) {
        printSnapshot(monitor.snapshot());
        std::cout << "Refreshing every " << intervalSec << "s...\n" << std::flush;
        for (int i = 0; i < intervalSec * 10 && g_running; ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "\nMonitor stopped.\n";
    return 0;
}
