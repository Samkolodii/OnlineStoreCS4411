#include "ProductDialog.h"

#include <QFormLayout>
#include <QPushButton>

ProductDialog::ProductDialog(Database* db, const QJsonObject& product, QWidget* parent) : QDialog(parent)
{

    //load the products
    m_db = db;
    m_productId = product["id"].toInt();


    if (m_productId == 0)
        setWindowTitle("Add product");
    else
        setWindowTitle("Edit product");
    setMinimumWidth(340);


    //UI of the store item's edit
    m_name = new QLineEdit(product["name"].toString());
    m_category = new QLineEdit(product["category"].toString());
    m_price = new QDoubleSpinBox;
    m_price->setRange(0, 100000);
    m_price->setPrefix("$");
    m_price->setValue(product["price"].toDouble());
    m_stock = new QSpinBox;
    m_stock->setRange(0, 100000);
    m_stock->setValue(product["stock"].toInt());
    m_message = new QLabel;

    QPushButton* saveButton = new QPushButton("Save");

    QFormLayout* layout = new QFormLayout(this);
    layout->addRow("Name", m_name);
    layout->addRow("Category", m_category);
    layout->addRow("Price", m_price);
    layout->addRow("Stock", m_stock);
    layout->addRow(saveButton);
    layout->addRow(m_message);

    connect(saveButton, &QPushButton::clicked, this, &ProductDialog::save);
}
//saving the infomation and adding the porduct of the db
void ProductDialog::save()
{
    if (m_name->text().trimmed().isEmpty() || m_category->text().trimmed().isEmpty()) {
        m_message->setText("Name and category are required");
        return;
    }

    QJsonObject product;
    product["id"] = m_productId;
    product["name"] = m_name->text().trimmed();
    product["category"] = m_category->text().trimmed();
    product["price"] = m_price->value();
    product["stock"] = m_stock->value();

    QJsonObject response = m_db->call("product_save", product);
    if (Database::ok(response))
        accept();
    else
        m_message->setText(response["message"].toString());
}
