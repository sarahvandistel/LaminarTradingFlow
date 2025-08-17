#pragma once
#include "EWrapper.h"
#include "EClientSocket.h"
#include "Contract.h"
#include "Order.h"
#include <mutex>
#include <unordered_map>
#include <vector>
#include <optional>
#include <string>
#include <atomic>

struct UnderlyingState { double last=0.0; long lastUpdateMs=0; };
struct OptionKey { int conId=0; char right='C'; double strike=0; std::string expiry; std::string tradingClass; };
struct OptionQuote { double bid=0, ask=0, last=0, iv=0, gamma=0; long tsMs=0; double minTick=0.05; };

class IbClient : public EWrapper {
public:
    IbClient();
    ~IbClient() override;

    bool connect(const char* host, int port, int clientId);
    void disconnect();

    // subscriptions
    void subUnderlyingSPX();
    void subOption(const OptionKey& k);
    void unsubAllOptions();

    // account
    void reqAvailableFundsUSD();

    // orders
    int placeLimit(int conId, const std::string& action, int qty, double lmtPrice, bool ioc, const std::string& orderRef);
    void cancelOrder(int orderId);

    // data access
    UnderlyingState getUnderlying() const;
    std::optional<OptionQuote> getOptionQuote(int conId) const;
    void getOpenPositions(/*out*/std::vector<std::tuple<OptionKey,int>>& pos) const;

    // EWrapper overrides: tickPrice, tickSize, tickOptionComputation, updateAccountValue, position, execDetails, orderStatus, etc.
    // (Implement in ib_client.cpp, update internal maps atomically)

private:
    EClientSocket* cli_;
    std::atomic<bool> connected_{false};
    // state
    mutable std::mutex mu_;
    UnderlyingState spx_;
    std::unordered_map<int, OptionQuote> optQuotes_; // key: conId
    // positions: conId -> qty (signed)
    std::unordered_map<int,int> positions_;
};
