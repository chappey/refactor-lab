// ======================================================================
//  SHOP ORDER PROCESSING  -  LEGACY VERSION
//  Software Engineering - Lab: Refactoring
//
//  Compile (any C++17 compiler), for example:
//      g++ -std=c++17 -Wall -Wextra -o shop shop.cpp
//  Run:
//      ./shop            (Windows: shop.exe)
// ======================================================================
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// ----------------------------------------------------------------------
//  Constants
// ----------------------------------------------------------------------
const double PREMIUM_DISCOUNT_RATE = 0.05;
const double PREMIUM_BONUS_DISCOUNT_RATE = 0.02;
const double VIP_DISCOUNT_RATE = 0.10;
const double VIP_BONUS_DISCOUNT_RATE = 0.05;
const double BONUS_DISCOUNT_THRESHOLD = 200.0;

const double SAVE10_DISCOUNT = 10.0;
const double SAVE10_MIN_SUBTOTAL = 50.0;
const double SAVE20_DISCOUNT = 20.0;
const double SAVE20_MIN_SUBTOTAL = 150.0;

const double US_TAX_RATE = 0.07;
const double CA_TAX_RATE = 0.12;
const double UK_TAX_RATE = 0.20;
const double DEFAULT_TAX_RATE = 0.0;
const double FOOD_TAX_RATE = 0.0;
const double BOOK_TAX_FACTOR = 0.5;

const double US_BASE_SHIPPING = 5.0;
const double CA_BASE_SHIPPING = 8.0;
const double UK_BASE_SHIPPING = 12.0;
const double DEFAULT_BASE_SHIPPING = 20.0;
const double HEAVY_WEIGHT_LIMIT_KG = 5.0;
const double EXTRA_WEIGHT_RATE_PER_KG = 1.5;
const double EXPRESS_SHIPPING_MULTIPLIER = 1.8;
const double FREE_SHIPPING_THRESHOLD = 100.0;

// ----------------------------------------------------------------------
//  Data classes
// ----------------------------------------------------------------------
struct Item {
  string name;
  string category;    // "BOOK", "FOOD", "ELEC", "CLOTH"
  double unit_price;  // price of ONE unit
  int quantity;
  double unit_weight; // weight in kg of ONE unit
};

class Order {
public:
  string customer_name; // customer name
  int customer_type;    // customer type: 0 = regular, 1 = premium, 2 = vip
  string country;       // "US", "CA", "UK" or any other country code
  bool is_express;      // express shipping?
  string coupon_code;   // "", "SAVE10", "SAVE20" or "FREESHIP"
  vector<Item> items;

  Order(string customer_name, int customer_type, string country,
        bool is_express, string coupon_code)
      : customer_name(customer_name), customer_type(customer_type),
        country(country), is_express(is_express), coupon_code(coupon_code) {}

  void addItem(string name, string category, double unit_price, int quantity,
               double unit_weight) {
    Item item;
    item.name = name;
    item.category = category;
    item.unit_price = unit_price;
    item.quantity = quantity;
    item.unit_weight = unit_weight;
    items.push_back(item);
  }
};

// ----------------------------------------------------------------------
//  Business logic
// ----------------------------------------------------------------------
class OrderProcessor {
public:
  double lineTotal(const Item &item) { return item.unit_price * item.quantity; }

  double lineWeight(const Item &item) {
    return item.unit_weight * item.quantity;
  }

  double countryShippingTax(string country)
  {
    double shipping_cost;
    if (country == "US")
      shipping_cost = US_BASE_SHIPPING;
    else if (country == "CA")
      shipping_cost = CA_BASE_SHIPPING;
    else if (country == "UK")
      shipping_cost = UK_BASE_SHIPPING;
    else
      shipping_cost = DEFAULT_BASE_SHIPPING;
    return shipping_cost;
  }

  // Shipping cost of an order.
  double calcShip(string country, double total_weight, bool is_express, string coupon_code, int customer_type, double discounted_subtotal) {
    double shipping_cost = countryShippingTax(country);
    if (coupon_code == "FREESHIP" || customer_type == 2 || (!is_express && discounted_subtotal >= FREE_SHIPPING_THRESHOLD)) {
      return 0.0;
    }

    
    if (total_weight > HEAVY_WEIGHT_LIMIT_KG)
      shipping_cost = shipping_cost + (total_weight - HEAVY_WEIGHT_LIMIT_KG) * EXTRA_WEIGHT_RATE_PER_KG;
    if (is_express)
      shipping_cost = shipping_cost * EXPRESS_SHIPPING_MULTIPLIER;
    return shipping_cost;
  }

  // Customer discount based on customer type and order subtotal.
  double calcCustomerDiscount(const Order &order, double subtotal) {
    double customer_discount = 0;
    if (order.customer_type == 0) {
      customer_discount = 0;
    } else if (order.customer_type == 1) {
      customer_discount = subtotal * PREMIUM_DISCOUNT_RATE;
      if (subtotal > BONUS_DISCOUNT_THRESHOLD)
        customer_discount =
            customer_discount + subtotal * PREMIUM_BONUS_DISCOUNT_RATE;
    } else if (order.customer_type == 2) {
      customer_discount = subtotal * VIP_DISCOUNT_RATE;
      if (subtotal > BONUS_DISCOUNT_THRESHOLD)
        customer_discount =
            customer_discount + subtotal * VIP_BONUS_DISCOUNT_RATE;
    }
    return customer_discount;
  }

  // Coupon discount based on coupon code and minimum subtotal.
  double calcCouponDiscount(const Order &order, double subtotal) {
    double coupon_discount = 0;
    if (order.coupon_code == "SAVE10" &&
        subtotal >= SAVE10_MIN_SUBTOTAL) {
      coupon_discount = SAVE10_DISCOUNT;
    } else if (order.coupon_code == "SAVE20" &&
               subtotal >= SAVE20_MIN_SUBTOTAL) {
      coupon_discount = SAVE20_DISCOUNT;
    }
    return coupon_discount;
  }

  // Taxes (the discounts are shared among the lines proportionally).
  double calcTax(const Order &order, double subtotal, double customer_discount,
                 double coupon_discount) {
    double tax = 0;
    for (size_t i = 0; i < order.items.size(); i++) {
      double tax_rate;
      if (order.country == "US")
        tax_rate = US_TAX_RATE;
      else if (order.country == "CA")
        tax_rate = CA_TAX_RATE;
      else if (order.country == "UK")
        tax_rate = UK_TAX_RATE;
      else
        tax_rate = DEFAULT_TAX_RATE;
      if (order.items[i].category == "FOOD")
        tax_rate = FOOD_TAX_RATE;
      else if (order.items[i].category == "BOOK")
        tax_rate = tax_rate * BOOK_TAX_FACTOR;
      double line_amount = lineTotal(order.items[i]);
      double discount_share = 0;
      if (subtotal > 0)
        discount_share =
            (customer_discount + coupon_discount) * line_amount / subtotal;
      tax += (line_amount - discount_share) * tax_rate;
    }
    return tax;
  }

  void printSeparator(char symbol) { cout << string(40, symbol) << endl; }

  void printAmountLine(const string &label, double amount) {
    cout << left << setw(30) << label << right << setw(10) << amount << endl;
  }

  void printInvoice(const Order &order, double subtotal,
                    double customer_discount, double coupon_discount,
                    double tax, double shipping_cost, double grand_total) {
    cout << fixed << setprecision(2);
    printSeparator('=');
    cout << "INVOICE for " << order.customer_name;
    if (order.customer_type == 0)
      cout << " (REGULAR)" << endl;
    else if (order.customer_type == 1)
      cout << " (PREMIUM)" << endl;
    else if (order.customer_type == 2)
      cout << " (VIP)" << endl;
    cout << "Ship to: " << order.country
         << (order.is_express ? " [EXPRESS]" : "") << endl;
    printSeparator('-');
    for (size_t i = 0; i < order.items.size(); i++) {
      cout << left << setw(14) << order.items[i].name << right << setw(3)
           << order.items[i].quantity << " x " << setw(8)
           << order.items[i].unit_price << " = " << setw(9)
           << lineTotal(order.items[i]) << endl;
    }
    printSeparator('-');
    printAmountLine("Subtotal:", subtotal);
    if (customer_discount > 0) {
      printAmountLine("Customer discount:", -customer_discount);
    }
    if (coupon_discount > 0) {
      printAmountLine("Coupon (" + order.coupon_code + "):", -coupon_discount);
    }
    printAmountLine("Tax:", tax);
    printAmountLine("Shipping:", shipping_cost);
    printAmountLine("TOTAL:", grand_total);
    printSeparator('=');
  }

  double calculate_subtotal(Order &order) {
    double subtotal = 0;
    for (size_t i = 0; i < order.items.size(); i++) {
      subtotal += lineTotal(order.items[i]);
    }
    return subtotal;
  }

  double calculate_total_weight(Order &order) {
    double total_weight = 0;
    for (size_t i = 0; i < order.items.size(); i++) {
      total_weight += lineWeight(order.items[i]);
    }
    return total_weight;
  }
  // Processes an order: computes all amounts, prints the invoice and
  // returns the grand total.
  double processOrder(Order &order) {
    double subtotal = calculate_subtotal(order);
    double total_weight = calculate_total_weight(order);

    double customer_discount = calcCustomerDiscount(order, subtotal);
    double coupon_discount = calcCouponDiscount(order, subtotal);
    double tax = calcTax(order, subtotal, customer_discount, coupon_discount);

    double discounted_subtotal = subtotal - customer_discount - coupon_discount;
    double shipping_cost =
        calcShip(order.country, total_weight, order.is_express,
                 order.coupon_code, order.customer_type, discounted_subtotal);
    double grand_total = discounted_subtotal + tax + shipping_cost;

    printInvoice(order, subtotal, customer_discount, coupon_discount, tax,
                 shipping_cost, grand_total);

    return grand_total;
  }
};

// ======================================================================
//  TEST DRIVER  -  *** DO NOT MODIFY FROM HERE DOWN ***
//  (The scenarios are your safety net. They must keep producing exactly
//   the same invoices and totals after every refactoring.)
// ======================================================================
static vector<Order> buildScenarios() {
  vector<Order> v;

  Order a("Alice", 0, "US", false, "");
  a.addItem("C++ Textbook", "BOOK", 59.90, 1, 0.9);
  a.addItem("USB Cable", "ELEC", 9.99, 2, 0.1);
  v.push_back(a);

  Order b("Bob", 1, "CA", false, "SAVE10");
  b.addItem("Laptop", "ELEC", 899.99, 1, 2.4);
  b.addItem("Mouse", "ELEC", 25.50, 2, 0.2);
  b.addItem("Coffee Beans", "FOOD", 12.75, 3, 0.5);
  v.push_back(b);

  Order c("Carol", 2, "UK", true, "SAVE20");
  c.addItem("Winter Jacket", "CLOTH", 120.00, 2, 1.2);
  c.addItem("Novel", "BOOK", 15.00, 4, 0.4);
  c.addItem("Chocolate", "FOOD", 4.50, 10, 0.1);
  v.push_back(c);

  Order d("Dave", 0, "MX", true, "");
  d.addItem("Monitor", "ELEC", 249.00, 3, 6.5);
  d.addItem("T-Shirt", "CLOTH", 18.00, 2, 0.3);
  v.push_back(d);

  Order e("Eve", 1, "US", false, "FREESHIP");
  e.addItem("Notebook", "BOOK", 4.25, 2, 0.3);
  e.addItem("Candy", "FOOD", 1.50, 4, 0.05);
  v.push_back(e);

  Order f("Frank", 0, "DE", false, ""); // empty cart (edge case)
  v.push_back(f);

  return v;
}

int main() {
  const double expected[] = {88.3751,  1014.9701, 316.0196,
                             859.7700, 14.0576,   20.0000};
  vector<Order> scenarios = buildScenarios();
  OrderProcessor processor;
  int passed = 0;

  for (size_t i = 0; i < scenarios.size(); i++) {
    double total = processor.processOrder(scenarios[i]);
    bool ok = (total - expected[i] < 0.005) && (expected[i] - total < 0.005);
    cout << "[CHECK] Scenario " << (i + 1) << ": " << (ok ? "PASS" : "FAIL")
         << " (total = " << total << ", expected = " << expected[i] << ")"
         << endl
         << endl;
    if (ok)
      passed++;
  }
  cout << "RESULT: " << passed << " / " << scenarios.size()
       << " scenarios passed" << endl;
  return (passed == (int)scenarios.size()) ? 0 : 1;
}
