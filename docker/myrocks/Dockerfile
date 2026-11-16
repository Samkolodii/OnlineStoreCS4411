# Same MariaDB as the main database, plus the MyRocks (RocksDB) plugin.
FROM mariadb:11.4
RUN apt-get update \
 && apt-get install -y mariadb-plugin-rocksdb \
 && rm -rf /var/lib/apt/lists/*
