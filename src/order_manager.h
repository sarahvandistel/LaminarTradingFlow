#pragma once
// NOTE: If your IDE flags this due to include errors, point the C/C++ extension's compilerPath to /usr/bin/g++
// (not /usr/local/cuda/bin/g++), or use compile_commands.json.

#include <chrono>
#include <functional>
#include <unordered_map>
#include <optional>
#include <string>
#include <cmath>

struct PricePack { double bid=0, ask=0, mid=0; double minTick=0.05; };
struct OrderRequest {
    int conId;
    std::string action; // "BUY" or "SELL"
    int quantity;
    double lmtMid;
    double lmtEdge; // ask for buys, bid for sells
    double minTick;
    bool ioc = true;
    std::string orderRef;
};

class OrderManager {
public:
    using Clock = std::chrono::steady_clock;
    using PlaceOrderFn = std::function<int(const OrderRequest&, double lmtPrice)>;
    using CancelOrderFn = std::function<void(int)>;

    explicit OrderManager(PlaceOrderFn place, CancelOrderFn cancel)
      : place_(std::move(place)), cancel_(std::move(cancel)) {}

    // returns ib orderId
    int placeWithEscalation(const OrderRequest& rq) {
        const double p0 = roundToTick(rq.lmtMid, rq.minTick);
        int id = place_(rq, p0);
        tickets_[id] = Ticket{rq, p0, Clock::now() + std::chrono::seconds(3), /*escalated*/false};
        return id;
    }

    void onOrderFilledOrCancelled(int orderId) { tickets_.erase(orderId); }

    void onUiTick() {
        const auto now = Clock::now();
        for (auto it = tickets_.begin(); it != tickets_.end(); ) {
            auto& [oid, t] = *it;
            if (!t.escalated && now >= t.deadline) {
                // escalate
                cancel_(oid);
                const double p1 = roundToTick(t.rq.lmtEdge, t.rq.minTick);
                int newId = place_(t.rq, p1);
                t.escalated = true;
                // re-key the ticket under new order id
                tickets_.erase(it++);
                tickets_[newId] = Ticket{t.rq, p1, now + std::chrono::seconds(2), true};
                continue;
            }
            ++it;
        }
    }

private:
    struct Ticket {
        OrderRequest rq;
        double workingPrice;
        Clock::time_point deadline;
        bool escalated;
    };
    std::unordered_map<int, Ticket> tickets_;
    PlaceOrderFn place_;
    CancelOrderFn cancel_;

    static double roundToTick(double px, double tick) {
        if (tick <= 0) return px;
        return std::round(px / tick) * tick;
    }
};
