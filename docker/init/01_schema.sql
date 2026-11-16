CREATE TABLE users (
    id            INT AUTO_INCREMENT PRIMARY KEY,
    username      VARCHAR(50)  NOT NULL UNIQUE,
    password_hash CHAR(64)     NOT NULL,
    role          ENUM('customer', 'admin') NOT NULL DEFAULT 'customer',
    full_name     VARCHAR(100) NOT NULL DEFAULT '',
    email         VARCHAR(100) NOT NULL DEFAULT ''
);

CREATE TABLE products (
    id       INT AUTO_INCREMENT PRIMARY KEY,
    name     VARCHAR(100)   NOT NULL,
    category VARCHAR(50)    NOT NULL,
    price    DECIMAL(10, 2) NOT NULL,
    stock    INT            NOT NULL
);

-- One row per product in a customer's cart.
CREATE TABLE cart_items (
    user_id    INT NOT NULL,
    product_id INT NOT NULL,
    quantity   INT NOT NULL,
    PRIMARY KEY (user_id, product_id),
    FOREIGN KEY (user_id) REFERENCES users (id) ON DELETE CASCADE,
    FOREIGN KEY (product_id) REFERENCES products (id) ON DELETE CASCADE
);

-- API keys the app can use. The app's key is in config/app_config.json.
CREATE TABLE api_keys (
    api_key VARCHAR(64) PRIMARY KEY
);

INSERT INTO api_keys VALUES ('cs4411-store-key');

-- the first admin account (admin / admin123)
INSERT INTO users (username, password_hash, role, full_name)
VALUES ('admin', SHA2('admin123', 256), 'admin', 'Store Admin');

-- a few products so the store isn't empty
INSERT INTO products (name, category, price, stock) VALUES
    ('Handmade Sweater',             'Clothes',     264.99, 12),
    ('Joggers',                      'Books',       37.95, 20),
    ('T-Shirt',                      'Electronics', 10.99, 45),
    ('Graphic T-Shirt',              'Electronics', 21.97, 40),
    ('Crew-neck Sweater',            'Kitchen',     40.99, 25),
    ('Hood-neck Sweater',            'Clothing',    39.99, 25);

-- The app's database account. It can use the store's tables, but nothing else.
CREATE USER 'store_app'@'%' IDENTIFIED BY 'store_app_pw';
GRANT SELECT, INSERT, UPDATE, DELETE ON store.* TO 'store_app'@'%';
