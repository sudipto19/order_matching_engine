#include "Orderbook.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <vector>
#include <string>

enum class ActionType
{
    Add,
    Cancel,
    Modify,
};

struct Information
{
    ActionType type_;
    OrderType orderType_;
    Side side_;
    Price price_;
    Quantity quantity_;
    OrderId orderId_;
};

struct Result
{
    std::size_t allCount_;
    std::size_t bidCount_;
    std::size_t askCount_;
};

std::vector<std::string_view> Split(const std::string_view& str, char delimiter)
{
    std::vector<std::string_view> columns;
    columns.reserve(5);
    std::size_t start_index{}, end_index{};
    while ((end_index = str.find(delimiter, start_index)) && end_index != std::string::npos)
    {
        auto distance = end_index - start_index;
        auto column = str.substr(start_index, distance);
        start_index = end_index + 1;
        columns.push_back(column);
    }
    columns.push_back(str.substr(start_index));
    return columns;
}

std::uint32_t ToNumber(const std::string_view& str)
{
    return static_cast<std::uint32_t>(std::stoull(std::string(str)));
}

Side ParseSide(const std::string_view& str)
{
    if (str == "B") return Side::Buy;
    else if (str == "S") return Side::Sell;
    else throw std::logic_error("Unknown Side");
}

OrderType ParseOrderType(const std::string_view& str)
{
    if (str == "FillAndKill") return OrderType::FillAndKill;
    else if (str == "GoodTillCancel") return OrderType::GoodTillCancel;
    else if (str == "GoodForDay") return OrderType::GoodForDay;
    else if (str == "FillOrKill") return OrderType::FillOrKill;
    else if (str == "Market") return OrderType::Market;
    else throw std::logic_error("Unknown OrderType");
}

bool TryParseInformation(const std::string_view& str, Information& action)
{
    auto value = str.at(0);
    auto values = Split(str, ' ');
    
    if (value == 'A')
    {
        action.type_ = ActionType::Add;
        action.side_ = ParseSide(values[1]);
        action.orderType_ = ParseOrderType(values[2]);
        action.price_ = ToNumber(values[3]);
        action.quantity_ = ToNumber(values[4]);
        action.orderId_ = ToNumber(values[5]);
    }
    else if (value == 'M')
    {
        action.type_ = ActionType::Modify;
        action.orderId_ = ToNumber(values[1]);
        action.side_ = ParseSide(values[2]);
        action.price_ = ToNumber(values[3]);
        action.quantity_ = ToNumber(values[4]);
    }
    else if (value == 'C')
    {
        action.type_ = ActionType::Cancel;
        action.orderId_ = ToNumber(values[1]);
    }
    else return false;

    return true;
}

bool TryParseResult(const std::string_view& str, Result& result)
{
    if (str.at(0) != 'R')
        return false;

    auto values = Split(str, ' ');
    result.allCount_ = ToNumber(values[1]);
    result.bidCount_ = ToNumber(values[2]);
    result.askCount_ = ToNumber(values[3]);

    return true;
}

bool RunTest(const std::string& filename)
{
    std::cout << "Running test: " << filename << "... ";
    
    std::string filepath = "OrderbookTest/TestFiles/" + filename;
    std::ifstream file(filepath);
    
    if (!file.is_open())
    {
        std::cout << "FAILED (Cannot open file)" << std::endl;
        return false;
    }

    std::vector<Information> actions;
    Result expectedResult;
    bool foundResult = false;
    
    std::string line;
    while (std::getline(file, line))
    {
        if (line.empty())
            break;

        const bool isResult = line.at(0) == 'R';
        
        if (!isResult)
        {
            Information action;
            if (TryParseInformation(line, action))
                actions.push_back(action);
        }
        else
        {
            TryParseResult(line, expectedResult);
            foundResult = true;
        }
    }

    if (!foundResult)
    {
        std::cout << "FAILED (No result specified)" << std::endl;
        return false;
    }

    // Execute test
    Orderbook orderbook;
    for (const auto& action : actions)
    {
        switch (action.type_)
        {
        case ActionType::Add:
        {
            auto order = std::make_shared<Order>(
                action.orderType_,
                action.orderId_,
                action.side_,
                action.price_,
                action.quantity_);
            const Trades& trades = orderbook.AddOrder(order);
            
            // Show trades if any occurred
            if (!trades.empty())
            {
                std::cout << std::endl << "  " << trades.size() << " trade(s) occurred:" << std::endl;
                for (const auto& trade : trades)
                {
                    std::cout << "    Buy Order #" << trade.GetBidTrade().orderId_ 
                              << " matched with Sell Order #" << trade.GetAskTrade().orderId_
                              << " at price " << trade.GetBidTrade().price_
                              << " for quantity " << trade.GetBidTrade().quantity_ << std::endl;
                }
            }
        }
        break;
        case ActionType::Modify:
        {
            OrderModify modify{
                action.orderId_,
                action.side_,
                action.price_,
                action.quantity_
            };
            orderbook.ModifyOrder(modify);
        }
        break;
        case ActionType::Cancel:
        {
            orderbook.CancelOrder(action.orderId_);
        }
        break;
        }
    }

    // Verify results
    const auto& orderbookInfos = orderbook.GetOrderInfos();
    bool passed = (orderbook.Size() == expectedResult.allCount_) &&
                  (orderbookInfos.GetBids().size() == expectedResult.bidCount_) &&
                  (orderbookInfos.GetAsks().size() == expectedResult.askCount_);

    if (passed)
    {
        std::cout << "PASSED" << std::endl;
        std::cout << "  Final state: " << orderbook.Size() << " total orders, "
                  << orderbookInfos.GetBids().size() << " bid levels, "
                  << orderbookInfos.GetAsks().size() << " ask levels" << std::endl;
    }
    else
    {
        std::cout << "FAILED" << std::endl;
        std::cout << "  Expected: " << expectedResult.allCount_ << " orders, "
                  << expectedResult.bidCount_ << " bids, "
                  << expectedResult.askCount_ << " asks" << std::endl;
        std::cout << "  Got:      " << orderbook.Size() << " orders, "
                  << orderbookInfos.GetBids().size() << " bids, "
                  << orderbookInfos.GetAsks().size() << " asks" << std::endl;
    }

    return passed;
}

int main()
{
    std::cout << "========================================" << std::endl;
    std::cout << "    ORDERBOOK TEST SUITE" << std::endl;
    std::cout << "========================================" << std::endl << std::endl;

    std::vector<std::string> testFiles = {
        "Cancel_Success.txt",
        "Match_GoodTillCancel.txt",
        "Match_Market.txt",
        "Match_FillAndKill.txt",
        "Match_FillOrKill_Hit.txt",
        "Match_FillOrKill_Miss.txt",
        "Modify_Side.txt"
    };

    int passed = 0;
    int failed = 0;

    try {
        for (const auto& testFile : testFiles)
        {
            try {
                if (RunTest(testFile))
                    passed++;
                else
                    failed++;
            } catch (const std::exception& e) {
                std::cout << "FAILED (Exception: " << e.what() << ")" << std::endl;
                failed++;
            }
            std::cout << std::endl;
        }
    } catch (const std::exception& e) {
        std::cout << "Fatal error: " << e.what() << std::endl;
    }

    std::cout << "========================================" << std::endl;
    std::cout << "Test Results: " << passed << " passed, " << failed << " failed" << std::endl;
    std::cout << "========================================" << std::endl;

    return failed == 0 ? 0 : 1;
}
