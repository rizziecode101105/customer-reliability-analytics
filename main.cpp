#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <chrono>
#include <iomanip>
#include <limits>

using namespace std;
using namespace std::chrono;

// -------------------- ENUMS --------------------

enum OrderStatus {
    PLACED,
    SHIPPED,
    DELIVERED,
    CANCELLED,
    RETURNED
};

enum ReturnReason {
    WRONG_PACKAGE,
    LATE_DELIVERY,
    FUNCTIONAL_ISSUE,
    PRODUCT_MISMATCH,
    COLOUR_MISMATCH,
    SIZE_ISSUE,
    USED_PRODUCT,
    OTHER
};

enum OrderOutcome {
    RETAINED_OUTCOME,
    RETURNED_OUTCOME,
    CANCELLED_OUTCOME
};

const int RETURN_WINDOW_DAYS = 7;
const int MAX_RECENT_OUTCOMES = 10;

// -------------------- CUSTOMER --------------------

class customer {
private:
    int customerID;
    int totalOrders;
    int completeOrders;
    int totalReturns;
    int totalReplacements;
    int retainedOrders;

    vector<int> returnReasons;
    vector<OrderOutcome> recentOutcomes;
    double score;

public:
    explicit customer(int customerID)
        : customerID(customerID),
          totalOrders(0),
          completeOrders(0),
          totalReturns(0),
          totalReplacements(0),
          retainedOrders(0),
          score(50.0) {}

    void addOrder() {
        totalOrders++;
    }

    void completeOrder() {
        completeOrders++;
    }

    void addReturn(int reason, bool replacementRequested) {
        totalReturns++;
        returnReasons.push_back(reason);

        if (replacementRequested) {
            totalReplacements++;
        }
    }

    void retainOrder() {
        retainedOrders++;
    }

    void addOutcome(OrderOutcome outcome) {
        recentOutcomes.push_back(outcome);

        if (recentOutcomes.size() > MAX_RECENT_OUTCOMES) {
            recentOutcomes.erase(recentOutcomes.begin());
        }
    }

    int getCustomerID() const { return customerID; }
    int getTotalOrders() const { return totalOrders; }
    int getCompleteOrders() const { return completeOrders; }
    int getTotalReturns() const { return totalReturns; }
    int getTotalReplacements() const { return totalReplacements; }
    int getRetainedOrders() const { return retainedOrders; }
    double getScore() const { return score; }

    const vector<OrderOutcome>& getRecentOutcomes() const {
        return recentOutcomes;
    }

    void setScore(double newScore) {
        score = newScore;
    }
};

// -------------------- ORDER --------------------

class Order {
private:
    int orderID;
    int customerID;
    int productID;
    int price;                 // Price snapshot at the time of purchase
    OrderStatus status;
    int returnReason;
    bool replacementRequested;
    bool outcomeRecorded;
    system_clock::time_point deliveryTime;

public:
    Order(int orderID, int customerID, int productID, int price)
        : orderID(orderID),
          customerID(customerID),
          productID(productID),
          price(price),
          status(PLACED),
          returnReason(-1),
          replacementRequested(false),
          outcomeRecorded(false) {}

    bool updateStatus(OrderStatus newStatus) {
        if (status == PLACED &&
            (newStatus == SHIPPED || newStatus == CANCELLED)) {
            status = newStatus;
            return true;
        }

        if (status == SHIPPED && newStatus == DELIVERED) {
            status = newStatus;
            deliveryTime = system_clock::now();
            return true;
        }

        return false;
    }

    bool recordReturn(int reason, bool replacement) {
        if (status != DELIVERED || isReturnWindowExpired()) {
            return false;
        }

        if (reason < WRONG_PACKAGE || reason > OTHER) {
            return false;
        }

        returnReason = reason;
        replacementRequested = replacement;
        status = RETURNED;
        return true;
    }

    bool isReturnWindowExpired() const {
        if (status != DELIVERED) {
            return false;
        }

        auto now = system_clock::now();
        auto elapsed = duration_cast<hours>(now - deliveryTime).count();

        return elapsed >= RETURN_WINDOW_DAYS * 24;
    }

    bool markOutcomeRecorded() {
        if (outcomeRecorded) {
            return false;
        }

        outcomeRecorded = true;
        return true;
    }

    int getOrderID() const { return orderID; }
    int getCustomerID() const { return customerID; }
    int getProductID() const { return productID; }
    int getPrice() const { return price; }
    OrderStatus getStatus() const { return status; }
    int getReturnReason() const { return returnReason; }
    bool getReplacementRequested() const { return replacementRequested; }
};

// -------------------- PRODUCT --------------------

class Product {
private:
    int productID;
    string productName;
    string category;
    int price;
    double averageRating;
    int totalReviews;

public:
    Product(int productID, string productName, string category,
            int price, double averageRating, int totalReviews)
        : productID(productID),
          productName(std::move(productName)),
          category(std::move(category)),
          price(price),
          averageRating(averageRating),
          totalReviews(totalReviews) {}

    int getPrice() const { return price; }
    int getProductID() const { return productID; }
};

// -------------------- SCORING ENGINE --------------------

class ScoringEngine {
public:
    void updateScore(customer& c) {
        const vector<OrderOutcome>& outcomes = c.getRecentOutcomes();

        double newScore = 50.0;

        for (OrderOutcome outcome : outcomes) {
            if (outcome == RETAINED_OUTCOME) {
                newScore += 2.0;
            }
            // Returned and cancelled outcomes are neutral.
        }

        newScore = min(100.0, max(0.0, newScore));
        c.setScore(newScore);
    }
};

// -------------------- E-COMMERCE SYSTEM --------------------

class EcommerceSystem {
private:
    unordered_map<int, customer> customers;
    unordered_map<int, Product> products;
    unordered_map<int, Order> orders;
    ScoringEngine scoringEngine;

    void recordOutcome(int customerID, Order& order, OrderOutcome outcome) {
        // Prevent an order from contributing more than one outcome.
        if (!order.markOutcomeRecorded()) {
            return;
        }

        customer& c = customers.at(customerID);
        c.addOutcome(outcome);

        if (outcome == RETAINED_OUTCOME) {
            c.retainOrder();
        }

        scoringEngine.updateScore(c);
    }

public:
    bool addCustomer(int customerID) {
        if (customerID <= 0 || customers.find(customerID) != customers.end()) {
            return false;
        }

        customers.emplace(customerID, customer(customerID));
        return true;
    }

    bool addProduct(int productID, const string& productName,
                    const string& category, int price,
                    double averageRating, int totalReviews) {
        if (productID <= 0 ||
            products.find(productID) != products.end() ||
            productName.empty() || category.empty() ||
            price <= 0 || averageRating < 0.0 ||
            averageRating > 5.0 || totalReviews < 0) {
            return false;
        }

        if (totalReviews == 0 && averageRating != 0.0) {
            return false;
        }

        products.emplace(
            productID,
            Product(productID, productName, category, price,
                    averageRating, totalReviews)
        );

        return true;
    }

    bool placeOrder(int orderID, int customerID, int productID) {
        if (orderID <= 0 || orders.find(orderID) != orders.end()) {
            return false;
        }

        if (customers.find(customerID) == customers.end() ||
            products.find(productID) == products.end()) {
            return false;
        }

        int price = products.at(productID).getPrice();

        orders.emplace(
            orderID,
            Order(orderID, customerID, productID, price)
        );

        customers.at(customerID).addOrder();
        return true;
    }

    bool updateOrderStatus(int orderID, OrderStatus newStatus) {
        auto it = orders.find(orderID);

        if (it == orders.end()) {
            return false;
        }

        Order& order = it->second;
        int customerID = order.getCustomerID();

        if (!order.updateStatus(newStatus)) {
            return false;
        }

        if (newStatus == DELIVERED) {
            customers.at(customerID).completeOrder();
        } else if (newStatus == CANCELLED) {
            recordOutcome(customerID, order, CANCELLED_OUTCOME);
        }

        return true;
    }

    bool recordOrderReturn(int orderID, int reason,
                           bool replacementRequested) {
        auto it = orders.find(orderID);

        if (it == orders.end()) {
            return false;
        }

        Order& order = it->second;
        int customerID = order.getCustomerID();

        if (!order.recordReturn(reason, replacementRequested)) {
            return false;
        }

        customers.at(customerID).addReturn(reason, replacementRequested);
        recordOutcome(customerID, order, RETURNED_OUTCOME);

        return true;
    }

    void processExpiredReturnWindows() {
        for (auto& entry : orders) {
            Order& order = entry.second;

            if (order.getStatus() == DELIVERED &&
                order.isReturnWindowExpired()) {
                int customerID = order.getCustomerID();
                recordOutcome(customerID, order, RETAINED_OUTCOME);
            }
        }
    }

    void displayCustomerStatistics(int customerID) const {
        auto it = customers.find(customerID);

        if (it == customers.end()) {
            cout << "Customer not found.\n";
            return;
        }

        const customer& c = it->second;

        cout << "\nCustomer ID: " << c.getCustomerID()
             << "\nTotal orders: " << c.getTotalOrders()
             << "\nDelivered orders: " << c.getCompleteOrders()
             << "\nReturns: " << c.getTotalReturns()
             << "\nReplacements: " << c.getTotalReplacements()
             << "\nRetained orders: " << c.getRetainedOrders()
             << "\nReliability score: " << fixed << setprecision(2)
             << c.getScore() << "/100\n";
    }

    void displayTopK(int k) const {
        vector<pair<double, int>> ranking;

        for (const auto& entry : customers) {
            ranking.push_back({
                entry.second.getScore(),
                entry.first
            });
        }

        sort(ranking.begin(), ranking.end(),
             [](const auto& a, const auto& b) {
                 if (a.first != b.first) {
                     return a.first > b.first;
                 }
                 return a.second < b.second;
             });

        k = min(k, static_cast<int>(ranking.size()));

        cout << "\nTop " << k << " customers:\n";
        for (int i = 0; i < k; i++) {
            cout << "Customer " << ranking[i].second
                 << " | Score: " << ranking[i].first << '\n';
        }
    }

    void displayBottomK(int k) const {
        vector<pair<double, int>> ranking;

        for (const auto& entry : customers) {
            ranking.push_back({
                entry.second.getScore(),
                entry.first
            });
        }

        sort(ranking.begin(), ranking.end(),
             [](const auto& a, const auto& b) {
                 if (a.first != b.first) {
                     return a.first < b.first;
                 }
                 return a.second < b.second;
             });

        k = min(k, static_cast<int>(ranking.size()));

        cout << "\nBottom " << k << " customers:\n";
        for (int i = 0; i < k; i++) {
            cout << "Customer " << ranking[i].second
                 << " | Score: " << ranking[i].first << '\n';
        }
    }
};

// -------------------- MAIN: BASIC TEST --------------------

int main() {
    EcommerceSystem system;

    system.addCustomer(101);
    system.addCustomer(102);
    system.addCustomer(103);

    system.addProduct(1, "Headphones", "Electronics", 2000, 4.2, 150);
    system.addProduct(2, "T-Shirt", "Clothing", 800, 4.0, 80);

    // Customer 101: order delivered and later retained.
    system.placeOrder(1001, 101, 1);
    system.updateOrderStatus(1001, SHIPPED);
    system.updateOrderStatus(1001, DELIVERED);

    // Customer 102: order delivered and returned for a legitimate reason.
    system.placeOrder(1002, 102, 2);
    system.updateOrderStatus(1002, SHIPPED);
    system.updateOrderStatus(1002, DELIVERED);
    system.recordOrderReturn(1002, SIZE_ISSUE, false);

    // Customer 103: order cancelled before shipping.
    system.placeOrder(1003, 103, 1);
    system.updateOrderStatus(1003, CANCELLED);

    // For a quick demo, the return window is seven days.
    // In normal use, this function should be called periodically.
    // The delivered order above will become retained after seven days.

    system.displayCustomerStatistics(101);
    system.displayCustomerStatistics(102);
    system.displayCustomerStatistics(103);

    system.displayTopK(3);
    system.displayBottomK(3);

    return 0;
}
