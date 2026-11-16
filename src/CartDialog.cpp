#include "CartDialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

//Changing the value in to the monetary look
static QString money(double value)
{
    return "$" + QString::number(value, 'f', 2);
}

CartDialog::CartDialog(Database* db, QWidget* parent) : QDialog(parent)
{
    //connecting the db
    m_db = db;

    //title and size of the cart window
    setWindowTitle("My cart");
    resize(520, 320);

    //adding the table and the stuff
    m_table = new QTableWidget(0, 4);
    m_table->setHorizontalHeaderLabels({"Product", "Price", "Quantity", "Subtotal"});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);

    //adding the buttons
    m_total = new QLabel;
    QPushButton* removeButton = new QPushButton("Remove selected");
    QPushButton* checkoutButton = new QPushButton("Checkout");
    QPushButton* closeButton = new QPushButton("Close");


    //adding the buttons to the bottom of the screen
    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(m_total);
    bottom->addStretch();
    bottom->addWidget(removeButton);
    bottom->addWidget(checkoutButton);
    bottom->addWidget(closeButton);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(m_table);
    layout->addLayout(bottom);

    //giving the buttons a function
    connect(removeButton, &QPushButton::clicked, this, &CartDialog::removeSelected);
    connect(checkoutButton, &QPushButton::clicked, this, &CartDialog::checkout);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    //connecting the information of the cart_list
    loadCart();
}

void CartDialog::loadCart()
{
    m_items = m_db->call("cart_list")["data"].toArray();

    double total = 0;
    m_table->setRowCount(0);
    m_table->setRowCount(m_items.size());
    for (int row = 0; row < m_items.size(); row++) {
        QJsonObject item = m_items[row].toObject();
        double price = item["price"].toDouble();
        int quantity = item["quantity"].toInt();
        double subtotal = price * quantity;
        total += subtotal;

        m_table->setItem(row, 0, new QTableWidgetItem(item["name"].toString()));
        m_table->setItem(row, 1, new QTableWidgetItem(money(price)));
        m_table->setItem(row, 2, new QTableWidgetItem(QString::number(quantity)));
        m_table->setItem(row, 3, new QTableWidgetItem(money(subtotal)));
    }
    m_total->setText("Total: " + money(total));
}

void CartDialog::removeSelected()
{
    QList<QTableWidgetItem*> selected = m_table->selectedItems();
    if (selected.isEmpty())
        return;

    QJsonObject item = m_items[selected.first()->row()].toObject();
    m_db->call("cart_remove", {{"product_id", item["product_id"]}});
    loadCart();
}

void CartDialog::checkout()
{
    // write the receipt first, because the cart is empty after checking out
    QString receipt;
    double total = 0;
    for (int i = 0; i < m_items.size(); i++) {
        QJsonObject item = m_items[i].toObject();
        double price = item["price"].toDouble();
        int quantity = item["quantity"].toInt();
        double subtotal = price * quantity;
        total += subtotal;
        receipt += QString::number(quantity) + " x " + item["name"].toString()
                 + " (" + money(price) + " each) = " + money(subtotal) + "\n";
    }

    QJsonObject response = m_db->call("cart_checkout");
    if (!Database::ok(response)) {
        QMessageBox::warning(this, "Checkout", response["message"].toString());
        loadCart();
        return;
    }
    QMessageBox::information(this, "Checkout",
        "Thank you for your purchase!\n\n" + receipt + "\nTotal paid: " + money(total));
    accept();
}
