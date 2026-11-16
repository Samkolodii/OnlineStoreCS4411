# Online Store

A C++ / Qt desktop store. The data is in a MariaDB database that runs in
Docker. The app connects with an API key. Windows talk to the database
through `Database::call(action, json)`, which returns JSON answers.

The program starts in **`src/main.cpp`**. Build output goes in the **`build`**
folder only.

## Install (one time)

In Ubuntu:

```bash
sudo apt install -y g++ cmake ninja-build qt6-base-dev libqt6sql6-mysql libgl1-mesa-dev
```

## Run from the Ubuntu terminal

```bash
cd /mnt/c/Users/svkol/CLionProjects/FinalProjectCS4411
docker compose up -d
rm -rf build          # only needed if build was created on Windows
cmake -S . -B build -G Ninja
cmake --build build
./build/OnlineStore
```

Use this `build` folder only from Ubuntu. If CLion on Windows recreates it,
delete `build` again before building in Ubuntu.

Log in as `admin` / `admin123`, or click **Create an account** to make a
customer account.

## Database

MariaDB runs on port **4411** (`config/app_config.json`). Tables use
**InnoDB** (MariaDB’s default), which supports transactions for checkout.

## Stop the database

```bash
docker compose down
```
