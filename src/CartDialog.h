#pragma once

#include "Database.h"

#include <QDialog>
#include <QJsonArray>
#include <QLabel>
#include <QTableWidget>

// Shows what's in the customer's cart. They can remove items or buy everything.
class CartDialog : public QDialog {
    Q_OBJECT

public:
    CartDialog(Database* db, QWidget* parent);

private slots:
    void removeSelected();
    void checkout();

private:
    void loadCart();

    Database* m_db;
    QJsonArray m_items;
    QTableWidget* m_table;
    QLabel* m_total;
};
