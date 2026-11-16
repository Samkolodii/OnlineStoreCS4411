#include "Database.h"

#include <QFile>
#include <QJsonDocument>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

bool Database::connect()
{
    // read the connection settings from config/app_config.json
    QFile file(CONFIG_FILE);
    if (!file.open(QIODevice::ReadOnly)) {
        m_error = "Cannot open config/app_config.json";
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
        m_error = db.lastError().text();
        return false;
    }

    // the API key from the config file has to be in the api_keys table
    QSqlQuery query;
    query.prepare("SELECT api_key FROM api_keys WHERE api_key = ?");
    query.addBindValue(config["api_key"].toString());
    query.exec();
    if (!query.next()) {
        m_error = "Invalid API key";
        return false;
    }
    return true;
}

bool Database::logIn(const QString& username, const QString& password)
{
    QSqlQuery query;
    query.prepare("SELECT id, role FROM users WHERE username = ? AND password_hash = SHA2(?, 256)");
    query.addBindValue(username);
    query.addBindValue(password);
    query.exec();
    if (!query.next()) {
        m_error = "Wrong username or password";
        return false;
    }
    m_userId = query.value("id").toInt();
    m_role = query.value("role").toString();
    return true;
}

void Database::logOut()
{
    m_userId = 0;
    m_role = "";
}

// ===== accounts =====

bool Database::usernameTaken(const QString& username, int ignoreUserId)
{
    QSqlQuery query;
    query.prepare("SELECT id FROM users WHERE username = ? AND id <> ?");
    query.addBindValue(username);
    query.addBindValue(ignoreUserId);
    query.exec();
    return query.next();
}

bool Database::createAccount(const QString& username, const QString& fullName, const QString& email,
                             const QString& password, const QString& role)
{
    if (role == "admin" && !isAdmin()) {
        m_error = "Only admins can add admins";
        return false;
    }
    if (usernameTaken(username, 0)) {
        m_error = "Username is already taken";
        return false;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO users (username, password_hash, role, full_name, email) "
                  "VALUES (?, SHA2(?, 256), ?, ?, ?)");
    query.addBindValue(username);
    query.addBindValue(password);
    query.addBindValue(role);
    query.addBindValue(fullName);
    query.addBindValue(email);
    if (!query.exec()) {
        m_error = query.lastError().text();
        return false;
    }
    return true;
}

QJsonObject Database::account()
{
    QSqlQuery query;
    query.prepare("SELECT username, full_name, email, role FROM users WHERE id = ?");
    query.addBindValue(m_userId);
    query.exec();

    QJsonObject account;
    if (query.next()) {
        account["username"] = query.value("username").toString();
        account["full_name"] = query.value("full_name").toString();
        account["email"] = query.value("email").toString();
        account["role"] = query.value("role").toString();
    }
    return account;
}

bool Database::updateAccount(const QString& username, const QString& fullName, const QString& email,
                             const QString& newPassword, const QString& currentPassword)
{
    // you need your current password to change anything
    QSqlQuery check;
    check.prepare("SELECT id FROM users WHERE id = ? AND password_hash = SHA2(?, 256)");
    check.addBindValue(m_userId);
    check.addBindValue(currentPassword);
    check.exec();
    if (!check.next()) {
        m_error = "Current password is wrong";
        return false;
    }
    if (usernameTaken(username, m_userId)) {
        m_error = "Username is already taken";
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE users SET username = ?, full_name = ?, email = ? WHERE id = ?");
    query.addBindValue(username);
    query.addBindValue(fullName);
    query.addBindValue(email);
    query.addBindValue(m_userId);
    if (!query.exec()) {
        m_error = query.lastError().text();
        return false;
    }

    // an empty new password means keep the old one
    if (!newPassword.isEmpty()) {
        QSqlQuery password;
        password.prepare("UPDATE users SET password_hash = SHA2(?, 256) WHERE id = ?");
        password.addBindValue(newPassword);
        password.addBindValue(m_userId);
        password.exec();
    }
    return true;
}

// ===== products =====

QJsonArray Database::products(const QString& search)
{
    QSqlQuery query;
    query.prepare("SELECT id, name, category, price, stock FROM products WHERE name LIKE ? ORDER BY id");
    query.addBindValue("%" + search + "%");
    query.exec();

    QJsonArray list;
    while (query.next()) {
        QJsonObject product;
        product["id"] = query.value("id").toInt();
        product["name"] = query.value("name").toString();
        product["category"] = query.value("category").toString();
        product["price"] = query.value("price").toDouble();
        product["stock"] = query.value("stock").toInt();
        list.append(product);
    }
    return list;
}

// a product without an id is new, otherwise we update the one with that id
bool Database::saveProduct(const QJsonObject& product)
{
    if (!isAdmin()) {
        m_error = "Only admins can change products";
        return false;
    }

    int id = product["id"].toInt();
    QSqlQuery query;
    if (id == 0)
        query.prepare("INSERT INTO products (name, category, price, stock) VALUES (?, ?, ?, ?)");
    else
        query.prepare("UPDATE products SET name = ?, category = ?, price = ?, stock = ? WHERE id = ?");
    query.addBindValue(product["name"].toString());
    query.addBindValue(product["category"].toString());
    query.addBindValue(product["price"].toDouble());
    query.addBindValue(product["stock"].toInt());
    if (id != 0)
        query.addBindValue(id);

    if (!query.exec()) {
        m_error = query.lastError().text();
        return false;
    }
    return true;
}

bool Database::deleteProduct(int productId)
{
    if (!isAdmin()) {
        m_error = "Only admins can delete products";
        return false;
    }
    // remove cart rows first (MyRocks has no foreign-key cascade)
    QSqlQuery clearCart;
    clearCart.prepare("DELETE FROM cart_items WHERE product_id = ?");
    clearCart.addBindValue(productId);
    clearCart.exec();

    QSqlQuery query;
    query.prepare("DELETE FROM products WHERE id = ?");
    query.addBindValue(productId);
    return query.exec();
}

// ===== cart =====

QJsonArray Database::cart()
{
    QSqlQuery query;
    query.prepare("SELECT p.id, p.name, p.price, p.stock, c.quantity "
                  "FROM cart_items c JOIN products p ON p.id = c.product_id "
                  "WHERE c.user_id = ? ORDER BY p.name");
    query.addBindValue(m_userId);
    query.exec();

    QJsonArray items;
    while (query.next()) {
        QJsonObject item;
        item["product_id"] = query.value("id").toInt();
        item["name"] = query.value("name").toString();
        item["price"] = query.value("price").toDouble();
        item["stock"] = query.value("stock").toInt();
        item["quantity"] = query.value("quantity").toInt();
        items.append(item);
    }
    return items;
}

bool Database::addToCart(int productId, int quantity)
{
    if (m_role != "customer") {
        m_error = "Only customers have a cart";
        return false;
    }

    // how many are in stock
    QSqlQuery stockQuery;
    stockQuery.prepare("SELECT stock FROM products WHERE id = ?");
    stockQuery.addBindValue(productId);
    stockQuery.exec();
    if (!stockQuery.next()) {
        m_error = "That product doesn't exist anymore";
        return false;
    }
    int stock = stockQuery.value("stock").toInt();

    // how many are already in the cart
    QSqlQuery cartQuery;
    cartQuery.prepare("SELECT quantity FROM cart_items WHERE user_id = ? AND product_id = ?");
    cartQuery.addBindValue(m_userId);
    cartQuery.addBindValue(productId);
    cartQuery.exec();
    int inCart = 0;
    if (cartQuery.next())
        inCart = cartQuery.value("quantity").toInt();

    if (inCart + quantity > stock) {
        m_error = QString("Not enough in stock (%1 in stock, %2 already in your cart)").arg(stock).arg(inCart);
        return false;
    }

    QSqlQuery query;
    if (inCart == 0)
        query.prepare("INSERT INTO cart_items (quantity, user_id, product_id) VALUES (?, ?, ?)");
    else
        query.prepare("UPDATE cart_items SET quantity = ? WHERE user_id = ? AND product_id = ?");
    query.addBindValue(inCart + quantity);
    query.addBindValue(m_userId);
    query.addBindValue(productId);
    return query.exec();
}

bool Database::removeFromCart(int productId)
{
    QSqlQuery query;
    query.prepare("DELETE FROM cart_items WHERE user_id = ? AND product_id = ?");
    query.addBindValue(m_userId);
    query.addBindValue(productId);
    return query.exec();
}

bool Database::checkout()
{
    if (m_role != "customer") {
        m_error = "Only customers have a cart";
        return false;
    }

    QJsonArray items = cart();
    if (items.isEmpty()) {
        m_error = "Your cart is empty";
        return false;
    }

    // first make sure there is enough of everything
    for (const QJsonValue& value : items) {
        QJsonObject item = value.toObject();
        if (item["quantity"].toInt() > item["stock"].toInt()) {
            m_error = "Not enough " + item["name"].toString() + " in stock";
            return false;
        }
    }

    // lower the stock and empty the cart in one transaction, so it's all or nothing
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
            m_error = "Checkout failed";
            return false;
        }
    }

    QSqlQuery empty;
    empty.prepare("DELETE FROM cart_items WHERE user_id = ?");
    empty.addBindValue(m_userId);
    if (!empty.exec()) {
        db.rollback();
        m_error = "Checkout failed";
        return false;
    }

    db.commit();
    return true;
}
