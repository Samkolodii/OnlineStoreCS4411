# Online Store

A C++ / Qt desktop store. The data is in a MariaDB database that runs in
Docker. The app connects with an API key. Windows talk to the database
through `Database::call(action, json)`, which returns JSON answers.

## Install (one time)

Run in PowerShell, then restart your PC:

```powershell
wsl --install
winget install -e --id Docker.DockerDesktop
winget install -e --id MSYS2.MSYS2
```

Then install the compiler, Qt, and the build tools:

```powershell
C:\msys64\usr\bin\bash.exe -lc "pacman -Syu --noconfirm"
C:\msys64\usr\bin\bash.exe -lc "pacman -Syu --noconfirm"
C:\msys64\usr\bin\bash.exe -lc "pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-libmariadbclient mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja"
```

## Run

Open Docker Desktop first, then run in PowerShell:

```powershell
cd C:\Users\svkol\CLionProjects\FinalProjectCS4411
docker compose up -d
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake -S . -B build -G Ninja
cmake --build build
.\build\OnlineStore.exe
```

Log in as `admin` / `admin123`, or click **Create an account** to make a
customer account.

## Two databases

`docker compose up -d` starts both:

- **InnoDB** on port **4411** (default) — `config/app_config.json`
- **MyRocks** on port **4412** — `config/app_config_myrocks.json`

The app reads `config/app_config.json`. To use MyRocks instead, copy
`app_config_myrocks.json` over `app_config.json` (or change the port to 4412).

MyRocks tables are the same store data. They cannot use foreign keys, so the
app cleans up cart rows when a product is deleted.

There are no schema SQL files in the project anymore. The tables already live
in the Docker volumes. Do **not** run `docker compose down -v` unless you have
another way to recreate the tables, because that deletes the data permanently.

## Stop the database

```powershell
docker compose down      # stop (keeps the data)
```


## Start the application

```powershell
./build/OnlineStore.exe
```
