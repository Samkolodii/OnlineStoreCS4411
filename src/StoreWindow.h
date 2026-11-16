#pragma once

#include "Database.h"

#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QWidget>

// Main window after logging in: the product list, plus cart buttons for
// customers or product/admin buttons for admins.
class StoreWindow : public QWidget {
    Q_OBJECT

public:
    StoreWindow(Database* db, QWidget* loginWindow);

private slots:
    void loadProducts();
    void openAccount();
    void logOut();
    // customers
    void addToCart();
    void openCart();
    // admins
    void addProduct();
    void editProduct();
    void deleteProduct();
    void addAdmin();

private:
    void showUserName();
    int selectedRow();

    Database* m_db;
    QWidget* m_loginWindow;
    QJsonArray m_products;
    QLabel* m_userLabel;
    QLabel* m_message;
    QLineEdit* m_search;
    QTableWidget* m_table;
    QSpinBox* m_quantity = nullptr;  // only customers have one
};
