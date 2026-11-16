#include "StoreWindow.h"

#include "AccountDialog.h"
#include "CartDialog.h"
#include "ProductDialog.h"
#include "RegisterDialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

StoreWindow::StoreWindow(Database* db, QWidget* loginWindow)
{
    m_db = db;
    m_loginWindow = loginWindow;

    //main store's tag
    setWindowTitle("Online Store");
    setAttribute(Qt::WA_DeleteOnClose);
    resize(700, 450);

    //user label stuff
    m_userLabel = new QLabel;
    QPushButton* accountButton = new QPushButton("Account");
    QPushButton* logoutButton = new QPushButton("Log out");

    m_search = new QLineEdit;
    m_search->setPlaceholderText("Search products");
    //reload button to see changes in the re-stock of the items
    QPushButton* reloadButton = new QPushButton("Reload");

    m_table = new QTableWidget(0, 4);
    m_table->setHorizontalHeaderLabels({"Product", "Category", "Price", "Stock"});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);

    m_message = new QLabel;

    //top bar: who is logged in on the left, Account / Log out on the right
    QHBoxLayout* top = new QHBoxLayout;
    top->addWidget(m_userLabel);
    top->addStretch();
    top->addWidget(accountButton);
    top->addWidget(logoutButton);

    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->addWidget(m_search);
    searchRow->addWidget(reloadButton);

    // admins get the product buttons, customers get the cart buttons
    QHBoxLayout* buttons = new QHBoxLayout;
    if (m_db->isAdmin()) {
        QPushButton* addButton = new QPushButton("Add product");
        QPushButton* editButton = new QPushButton("Edit product");
        QPushButton* deleteButton = new QPushButton("Delete product");
        QPushButton* adminButton = new QPushButton("Add admin");
        buttons->addWidget(addButton);
        buttons->addWidget(editButton);
        buttons->addWidget(deleteButton);
        buttons->addStretch();
        buttons->addWidget(adminButton);
        connect(addButton, &QPushButton::clicked, this, &StoreWindow::addProduct);
        connect(editButton, &QPushButton::clicked, this, &StoreWindow::editProduct);
        connect(deleteButton, &QPushButton::clicked, this, &StoreWindow::deleteProduct);
        connect(adminButton, &QPushButton::clicked, this, &StoreWindow::addAdmin);
    } else {
        m_quantity = new QSpinBox;
        m_quantity->setRange(1, 99);
        QPushButton* addButton = new QPushButton("Add to cart");
        QPushButton* cartButton = new QPushButton("View cart");
        buttons->addWidget(new QLabel("Quantity"));
        buttons->addWidget(m_quantity);
        buttons->addWidget(addButton);
        buttons->addStretch();
        buttons->addWidget(cartButton);
        connect(addButton, &QPushButton::clicked, this, &StoreWindow::addToCart);
        connect(cartButton, &QPushButton::clicked, this, &StoreWindow::openCart);
    }

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addLayout(searchRow);
    layout->addWidget(m_table);
    layout->addLayout(buttons);
    layout->addWidget(m_message);

    connect(accountButton, &QPushButton::clicked, this, &StoreWindow::openAccount);
    connect(logoutButton, &QPushButton::clicked, this, &StoreWindow::logOut);
    connect(m_search, &QLineEdit::textChanged, this, &StoreWindow::loadProducts);
    connect(reloadButton, &QPushButton::clicked, this, &StoreWindow::loadProducts);

    showUserName();
    loadProducts();
}

void StoreWindow::showUserName()
{
    QJsonObject account = m_db->call("account_get")["data"].toObject();
    m_userLabel->setText("Signed in as " + account["username"].toString() + " (" + account["role"].toString() + ")");
}

void StoreWindow::loadProducts()
{
    m_products = m_db->call("products", {{"search", m_search->text()}})["data"].toArray();

    m_table->setRowCount(0);  // also clears the selection
    m_table->setRowCount(m_products.size());
    for (int row = 0; row < m_products.size(); row++) {
        QJsonObject product = m_products[row].toObject();
        m_table->setItem(row, 0, new QTableWidgetItem(product["name"].toString()));
        m_table->setItem(row, 1, new QTableWidgetItem(product["category"].toString()));
        m_table->setItem(row, 2, new QTableWidgetItem("$" + QString::number(product["price"].toDouble(), 'f', 2)));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::number(product["stock"].toInt())));
    }
}

// Returns the row picked in the table, or -1 if nothing is picked.
int StoreWindow::selectedRow()
{
    QList<QTableWidgetItem*> selected = m_table->selectedItems();
    if (selected.isEmpty()) {
        m_message->setText("Select a product first.");
        return -1;
    }
    return selected.first()->row();
}

void StoreWindow::openAccount()
{
    AccountDialog dialog(m_db, this);
    if (dialog.exec() == QDialog::Accepted) {
        showUserName();
        m_message->setText("Account updated.");
    }
}

void StoreWindow::logOut()
{
    // show the login window before closing this one, or Qt quits the app
    m_db->logOut();
    m_loginWindow->show();
    close();
}

// ===== customers =====

void StoreWindow::addToCart()
{
    int row = selectedRow();
    if (row == -1)
        return;

    QJsonObject product = m_products[row].toObject();
    QJsonObject response = m_db->call("cart_add", {
        {"product_id", product["id"]},
        {"quantity", m_quantity->value()},
    });
    if (Database::ok(response))
        m_message->setText("Added " + QString::number(m_quantity->value()) + " x " + product["name"].toString() + " to your cart.");
    else
        m_message->setText(response["message"].toString());
}

void StoreWindow::openCart()
{
    CartDialog dialog(m_db, this);
    dialog.exec();
    loadProducts();  // the stock changes if they checked out
}

// ===== admins =====

void StoreWindow::addProduct()
{
    // "Add" opens the same form as "Edit", just empty
    ProductDialog dialog(m_db, QJsonObject(), this);
    if (dialog.exec() == QDialog::Accepted) {
        m_message->setText("Product added.");
        loadProducts();
    }
}

void StoreWindow::editProduct()
{
    int row = selectedRow();
    if (row == -1)
        return;

    ProductDialog dialog(m_db, m_products[row].toObject(), this);
    if (dialog.exec() == QDialog::Accepted) {
        m_message->setText("Product saved.");
        loadProducts();
    }
}

void StoreWindow::deleteProduct()
{
    int row = selectedRow();
    if (row == -1)
        return;

    QJsonObject product = m_products[row].toObject();
    QString question = "Delete \"" + product["name"].toString() + "\"?";
    if (QMessageBox::question(this, "Delete product", question) != QMessageBox::Yes)
        return;

    m_db->call("product_delete", {{"id", product["id"]}});
    m_message->setText("Product deleted.");
    loadProducts();
}

void StoreWindow::addAdmin()
{
    RegisterDialog dialog(m_db, true, this);
    if (dialog.exec() == QDialog::Accepted)
        m_message->setText("Admin account " + dialog.username() + " created.");
}
