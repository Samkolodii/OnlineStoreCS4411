-- Tables used by src/Database.cpp. InnoDB so checkout can commit or roll back.

CREATE TABLE users (
    id            INT AUTO_INCREMENT PRIMARY KEY,
    username      VARCHAR(255) NOT NULL UNIQUE,
    password_hash CHAR(64)     NOT NULL,          -- SHA2(password, 256)
    role          VARCHAR(20)  NOT NULL,          -- 'customer' or 'admin'
    full_name     VARCHAR(255) NOT NULL,
    email         VARCHAR(255) NOT NULL
) ENGINE=InnoDB;

CREATE TABLE products (
    id       INT AUTO_INCREMENT PRIMARY KEY,
    name     VARCHAR(255)   NOT NULL,
    category VARCHAR(255)   NOT NULL,
    price    DECIMAL(10, 2) NOT NULL,
    stock    INT            NOT NULL
) ENGINE=InnoDB;

CREATE TABLE cart_items (
    user_id    INT NOT NULL,
    product_id INT NOT NULL,
    quantity   INT NOT NULL,
    PRIMARY KEY (user_id, product_id),
    FOREIGN KEY (user_id)    REFERENCES users(id),
    FOREIGN KEY (product_id) REFERENCES products(id)
) ENGINE=InnoDB;

CREATE TABLE api_keys (
    api_key VARCHAR(255) PRIMARY KEY
) ENGINE=InnoDB;
