#pragma once

#include "Database.h"

#include <QDialog>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>

// Form for adding a new product or editing one (admins only).
class ProductDialog : public QDialog {
    Q_OBJECT

public:
    // pass an empty QJsonObject to add a new product
    ProductDialog(Database* db, const QJsonObject& product, QWidget* parent);

private slots:
    void save();

private:
    Database* m_db;
    int m_productId;  // 0 = new product
    QLineEdit* m_name;
    QLineEdit* m_category;
    QDoubleSpinBox* m_price;
    QSpinBox* m_stock;
    QLabel* m_message;
};
