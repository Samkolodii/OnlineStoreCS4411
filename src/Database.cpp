#include "Database.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

static QJsonObject success(const QJsonValue& data = QJsonValue::Null)
{
    return {{"status", "ok"}, {"data", data}};
}

static QJsonObject failure(const QString& message)
{
    return {{"status", "error"}, {"message", message}};
}

bool Database::connect(QString& error)
{
    QFile file(CONFIG_FILE);
    if (!file.open(QIODevice::ReadOnly)) {
        error = "Cannot open config/app_config.json";
        return false;
    }
    QJsonObject config = QJsonDocument::fromJson(file.readAll()).object();

    QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL");
    db.setHostName(config["host"].toString());
    db.setPort(config["port"].toInt());
    db.setDatabaseName(config["database"].toString());
    db.setUserName(config["user"].toString());
    db.setPassword(config["password"].toString());
    if (!db.open()) {
        error = db.lastError().text();
        return false;
    }

    // API key from the config file must be in the api_keys table
    QSqlQuery query;
    query.prepare("SELECT 1 FROM api_keys WHERE api_key = ?");
    query.addBindValue(config["api_key"].toString());
    query.exec();
    if (!query.next()) {
        error = "Invalid API key";
        return false;
    }
    return true;
}

QJsonObject Database::call(const QString& action, QJsonObject request)
{
    // ===== login / register (no login required) =====
    if (action == "login") {
        QSqlQuery query;
        query.prepare("SELECT id, username, role FROM users "
                      "WHERE username = ? AND password_hash = SHA2(?, 256)");
        query.addBindValue(request["username"].toString());
        query.addBindValue(request["password"].toString());
        query.exec();
        if (!query.next())
            return failure("Wrong username or password");
        m_userId = query.value(0).toInt();
        m_role = query.value(2).toString();
        return success(QJsonObject{
            {"username", query.value(1).toString()},
            {"role", m_role},
        });
    }

    if (action == "register" || (action == "admin_create" && m_role == "admin")) {
        QString username = request["username"].toString();
        QSqlQuery taken;
        taken.prepare("SELECT 1 FROM users WHERE username = ?");
        taken.addBindValue(username);
        taken.exec();
        if (taken.next())
            return failure("Username is already taken");

        QSqlQuery query;
        query.prepare("INSERT INTO users (username, password_hash, role, full_name, email) "
                      "VALUES (?, SHA2(?, 256), ?, ?, ?)");
        query.addBindValue(username);
        query.addBindValue(request["password"].toString());
        query.addBindValue(action == "register" ? "customer" : "admin");
        query.addBindValue(request["full_name"].toString());
        query.addBindValue(request["email"].toString());
        if (!query.exec())
            return failure(query.lastError().text());
        return success();
    }

    if (m_userId == 0)
        return failure("Please log in first");

    // ===== logged-in actions =====
    if (action == "products") {
        QSqlQuery query;
        query.prepare("SELECT id, name, category, price, stock FROM products "
                      "WHERE name LIKE ? ORDER BY id");
        query.addBindValue("%" + request["search"].toString() + "%");
        query.exec();

        QJsonArray list;
        while (query.next()) {
            list.append(QJsonObject{
                {"id", query.value(0).toInt()},
                {"name", query.value(1).toString()},
                {"category", query.value(2).toString()},
                {"price", query.value(3).toDouble()},
                {"stock", query.value(4).toInt()},
            });
        }
        return success(list);
    }

    if (action == "account_get") {
        QSqlQuery query;
        query.prepare("SELECT username, role, full_name, email FROM users WHERE id = ?");
        query.addBindValue(m_userId);
        query.exec();
        query.next();
        return success(QJsonObject{
            {"username", query.value(0).toString()},
            {"role", query.value(1).toString()},
            {"full_name", query.value(2).toString()},
            {"email", query.value(3).toString()},
        });
    }

    if (action == "account_update") {
        QSqlQuery check;
        check.prepare("SELECT 1 FROM users WHERE id = ? AND password_hash = SHA2(?, 256)");
        check.addBindValue(m_userId);
        check.addBindValue(request["current_password"].toString());
        check.exec();
        if (!check.next())
            return failure("Current password is wrong");

        QSqlQuery taken;
        taken.prepare("SELECT 1 FROM users WHERE username = ? AND id <> ?");
        taken.addBindValue(request["username"].toString());
        taken.addBindValue(m_userId);
        taken.exec();
        if (taken.next())
            return failure("Username is already taken");

        QSqlQuery query;
        query.prepare("UPDATE users SET username = ?, full_name = ?, email = ?, "
                      "password_hash = IF(? = '', password_hash, SHA2(?, 256)) WHERE id = ?");
        query.addBindValue(request["username"].toString());
        query.addBindValue(request["full_name"].toString());
        query.addBindValue(request["email"].toString());
        query.addBindValue(request["new_password"].toString());
        query.addBindValue(request["new_password"].toString());
        query.addBindValue(m_userId);
        if (!query.exec())
            return failure(query.lastError().text());
        return success();
    }

    // ===== customers =====
    if (action == "cart_list" && m_role == "customer") {
        QSqlQuery query;
        query.prepare("SELECT p.id, p.name, p.price, c.quantity "
                      "FROM cart_items c JOIN products p ON p.id = c.product_id "
                      "WHERE c.user_id = ? ORDER BY p.name");
        query.addBindValue(m_userId);
        query.exec();

        QJsonArray items;
        while (query.next()) {
            items.append(QJsonObject{
                {"product_id", query.value(0).toInt()},
                {"name", query.value(1).toString()},
                {"price", query.value(2).toDouble()},
                {"quantity", query.value(3).toInt()},
            });
        }
        return success(items);
    }

    if (action == "cart_add" && m_role == "customer") {
        int productId = request["product_id"].toInt();
        int quantity = request["quantity"].toInt();

        QSqlQuery stockQuery;
        stockQuery.prepare("SELECT stock FROM products WHERE id = ?");
        stockQuery.addBindValue(productId);
        stockQuery.exec();
        if (!stockQuery.next())
            return failure("That product doesn't exist anymore");
        int stock = stockQuery.value(0).toInt();

        QSqlQuery cartQuery;
        cartQuery.prepare("SELECT quantity FROM cart_items WHERE user_id = ? AND product_id = ?");
        cartQuery.addBindValue(m_userId);
        cartQuery.addBindValue(productId);
        cartQuery.exec();
        int inCart = cartQuery.next() ? cartQuery.value(0).toInt() : 0;

        if (inCart + quantity > stock)
            return failure("Not enough in stock");

        QSqlQuery query;
        query.prepare("INSERT INTO cart_items (user_id, product_id, quantity) VALUES (?, ?, ?) "
                      "ON DUPLICATE KEY UPDATE quantity = quantity + VALUES(quantity)");
        query.addBindValue(m_userId);
        query.addBindValue(productId);
        query.addBindValue(quantity);
        if (!query.exec())
            return failure(query.lastError().text());
        return success();
    }

    if (action == "cart_remove" && m_role == "customer") {
        QSqlQuery query;
        query.prepare("DELETE FROM cart_items WHERE user_id = ? AND product_id = ?");
        query.addBindValue(m_userId);
        query.addBindValue(request["product_id"].toInt());
        query.exec();
        return success();
    }

    if (action == "cart_checkout" && m_role == "customer") {
        // reuse cart_list so we know prices/stock/quantities
        QJsonArray items = call("cart_list")["data"].toArray();
        if (items.isEmpty())
            return failure("Your cart is empty");

        for (const QJsonValue& value : items) {
            QJsonObject item = value.toObject();
            QSqlQuery stock;
            stock.prepare("SELECT stock, name FROM products WHERE id = ?");
            stock.addBindValue(item["product_id"].toInt());
            stock.exec();
            stock.next();
            if (item["quantity"].toInt() > stock.value(0).toInt())
                return failure("Not enough " + stock.value(1).toString() + " in stock");
        }

        QSqlDatabase db = QSqlDatabase::database();
        db.transaction();
        for (const QJsonValue& value : items) {
            QJsonObject item = value.toObject();
            QSqlQuery update;
            update.prepare("UPDATE products SET stock = stock - ? WHERE id = ?");
            update.addBindValue(item["quantity"].toInt());
            update.addBindValue(item["product_id"].toInt());
            if (!update.exec()) {
                db.rollback();
                return failure("Checkout failed");
            }
        }
        QSqlQuery empty;
        empty.prepare("DELETE FROM cart_items WHERE user_id = ?");
        empty.addBindValue(m_userId);
        if (!empty.exec()) {
            db.rollback();
            return failure("Checkout failed");
        }
        db.commit();
        return success();
    }

    // ===== admins =====
    if (action == "product_save" && m_role == "admin") {
        QSqlQuery query;
        if (request["id"].toInt() == 0) {
            query.prepare("INSERT INTO products (name, category, price, stock) VALUES (?, ?, ?, ?)");
        } else {
            query.prepare("UPDATE products SET name = ?, category = ?, price = ?, stock = ? WHERE id = ?");
        }
        query.addBindValue(request["name"].toString());
        query.addBindValue(request["category"].toString());
        query.addBindValue(request["price"].toDouble());
        query.addBindValue(request["stock"].toInt());
        if (request["id"].toInt() != 0)
            query.addBindValue(request["id"].toInt());
        if (!query.exec())
            return failure(query.lastError().text());
        return success();
    }

    if (action == "product_delete" && m_role == "admin") {
        // MyRocks has no foreign-key cascade, so clear cart rows first
        QSqlQuery clearCart;
        clearCart.prepare("DELETE FROM cart_items WHERE product_id = ?");
        clearCart.addBindValue(request["id"].toInt());
        clearCart.exec();

        QSqlQuery query;
        query.prepare("DELETE FROM products WHERE id = ?");
        query.addBindValue(request["id"].toInt());
        query.exec();
        return success();
    }

    return failure("You are not allowed to do that");
}
