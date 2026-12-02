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
//  Data classes
// ----------------------------------------------------------------------
struct Item {
  string name;
  string category;   // "BOOK", "FOOD", "ELEC", "CLOTH"
  double price; // price of ONE unit
  int quantity;
  double weight; // weight in kg of ONE unit
};

// enum class CustomerType {REGULAR, PREMIUM, VIP};

class Order {
public:
  string customer;    // customer name
  int customer_type;      // customer type: 0 = regular, 1 = premium, 2 = vip
  string country; // "US", "CA", "UK" or any other country code
  bool is_express;   // is_express shipping?
  string coupon_code;  // "", "SAVE10", "SAVE20" or "FREESHIP"
  vector<Item> items;

  Order(string coupon_discount, int t, string ctry, bool e, string cp) {
    customer = coupon_discount;
    customer_type = t;
    country = ctry;
    is_express = e;
    coupon_code = cp;
  }

  void addItem(string n, string cat, double p, int q, double w) {
    Item it;
    it.name = n;
    it.category = cat;
    it.price = p;
    it.quantity = q;
    it.weight = w;
    items.push_back(it);
  }
};

// ----------------------------------------------------------------------
//  Business logic
// ----------------------------------------------------------------------
class OrderProcessor {
public:
  double lineTotal(const Item &it) { return it.price * it.quantity; }

  double lineWeight(const Item &it) { return it.weight * it.quantity; }

  // Shipping cost of an order.
  double calcShip(string country, double weight, bool is_express, string coupon_code, int customer_type, double amount) {
    double shipping_tax;
    if (coupon_code == "FREESHIP" || customer_type == 2 || (!is_express && amount >= 100)) {
      shipping_tax = 0;
    } else {
      if (country == "US")
        shipping_tax = 5.0;
      else if (country == "CA")
        shipping_tax = 8.0;
      else if (country == "UK")
        shipping_tax = 12.0;
      else
        shipping_tax = 20.0;
      if (weight > 5)
        shipping_tax = shipping_tax + (weight - 5) * 1.5;
      if (is_express)
        shipping_tax = shipping_tax * 1.8;
    }
    return shipping_tax;
  }

  // Customer discount based on customer type and order subtotal.
  double calcCustomerDiscount(const Order &o, double total) {
    double customer_discount = 0;
    if (o.customer_type == 0) {
      customer_discount = 0;
    } else if (o.customer_type == 1) {
      customer_discount = total * 0.05;
      if (total > 200)
        customer_discount = customer_discount + total * 0.02;
    } else if (o.customer_type == 2) {
      customer_discount = total * 0.10;
      if (total > 200)
        customer_discount = customer_discount + total * 0.05;
    }
    return customer_discount;
  }

  // Coupon discount based on coupon code and minimum subtotal.
  double calcCouponDiscount(const Order &o, double total) {
    double coupon_discount = 0;
    if (o.coupon_code == "SAVE10" && total >= 50) {
      coupon_discount = 10;
    } else if (o.coupon_code == "SAVE20" && total >= 150) {
      coupon_discount = 20;
    }
    return coupon_discount;
  }

  // Taxes (the discounts are shared among the lines proportionally).
  double calcTax(const Order &o, double total, double customer_discount,
                 double coupon_discount) {
    double tax = 0;
    for (size_t i = 0; i < o.items.size(); i++) {
      double tax_rate;
      if (o.country == "US")
        tax_rate = 0.07;
      else if (o.country == "CA")
        tax_rate = 0.12;
      else if (o.country == "UK")
        tax_rate = 0.20;
      else
        tax_rate = 0.0;
      if (o.items[i].category == "FOOD")
        tax_rate = 0;
      else if (o.items[i].category == "BOOK")
        tax_rate = tax_rate / 2;
      double line = lineTotal(o.items[i]);
      double share = 0;
      if (total > 0)
        share = (customer_discount + coupon_discount) * line / total;
      tax += (line - share) * tax_rate;
    }
    return tax;
  }

  void printSeparator(char ch) { cout << string(40, ch) << endl; }

  void printAmountLine(const string &label, double amount) {
    cout << left << setw(30) << label << right << setw(10) << amount << endl;
  }

  void printInvoice(const Order &o, double total, double customer_discount,
                    double coupon_discount, double tax, double ship,
                    double grandtotal) {
    cout << fixed << setprecision(2);
    printSeparator('=');
    cout << "INVOICE for " << o.customer;
    if (o.customer_type == 0)
      cout << " (REGULAR)" << endl;
    else if (o.customer_type == 1)
      cout << " (PREMIUM)" << endl;
    else if (o.customer_type == 2)
      cout << " (VIP)" << endl;
    cout << "Ship to: " << o.country << (o.is_express ? " [EXPRESS]" : "")
         << endl;
    printSeparator('-');
    for (size_t i = 0; i < o.items.size(); i++) {
      cout << left << setw(14) << o.items[i].name << right << setw(3)
           << o.items[i].quantity << " x " << setw(8) << o.items[i].price
           << " = " << setw(9) << lineTotal(o.items[i]) << endl;
    }
    printSeparator('-');
    printAmountLine("Subtotal:", total);
    if (customer_discount > 0) {
      printAmountLine("Customer discount:", -customer_discount);
    }
    if (coupon_discount > 0) {
      printAmountLine("Coupon (" + o.coupon_code + "):", -coupon_discount);
    }
    printAmountLine("Tax:", tax);
    printAmountLine("Shipping:", ship);
    printAmountLine("TOTAL:", grandtotal);
    printSeparator('=');
  }

  // Processes an order: computes all amounts, prints the invoice and
  // returns the grand total.
  double processOrder(Order &o) {
    double total = 0;
    double weight = 0;
    for (size_t i = 0; i < o.items.size(); i++) {
      total += lineTotal(o.items[i]);
      weight += lineWeight(o.items[i]);
    }

    double customer_discount = calcCustomerDiscount(o, total);
    double coupon_discount = calcCouponDiscount(o, total);
    double tax = calcTax(o, total, customer_discount, coupon_discount);

    double subtotal = total - customer_discount - coupon_discount;
    double ship = calcShip(o.country, weight, o.is_express, o.coupon_code,
                           o.customer_type, subtotal);
    double grandtotal = subtotal + tax + ship;

    printInvoice(o, total, customer_discount, coupon_discount, tax, ship,
                 grandtotal);

    return grandtotal;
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
