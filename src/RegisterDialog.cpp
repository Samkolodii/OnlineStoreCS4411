#include "RegisterDialog.h"

#include <QFormLayout>
#include <QPushButton>

RegisterDialog::RegisterDialog(Database* db, bool makeAdmin, QWidget* parent) : QDialog(parent)
{
    m_db = db;
    m_makeAdmin = makeAdmin;

    //making UI of the add admin account
    if (makeAdmin)
        setWindowTitle("Create admin account");
    else
        setWindowTitle("Create account");
    setMinimumWidth(340);

    m_username = new QLineEdit;
    m_fullName = new QLineEdit;
    m_email = new QLineEdit;
    m_password = new QLineEdit;
    m_password->setEchoMode(QLineEdit::Password);
    m_confirm = new QLineEdit;
    m_confirm->setEchoMode(QLineEdit::Password);
    m_message = new QLabel;

    QPushButton* createButton = new QPushButton("Create account");

    QFormLayout* layout = new QFormLayout(this);
    layout->addRow("Username", m_username);
    layout->addRow("Full name", m_fullName);
    layout->addRow("Email", m_email);
    layout->addRow("Password", m_password);
    layout->addRow("Confirm password", m_confirm);
    layout->addRow(createButton);
    layout->addRow(m_message);

    connect(createButton, &QPushButton::clicked, this, &RegisterDialog::submit);
}


//creating an admin account and adding to the db
void RegisterDialog::submit()
{
    if (username().isEmpty() || m_password->text().isEmpty()) {
        m_message->setText("Username and password are required");
        return;
    }
    if (m_password->text() != m_confirm->text()) {
        m_message->setText("Passwords do not match");
        return;
    }

    QJsonObject response = m_db->call(m_makeAdmin ? "admin_create" : "register", {
        {"username", username()},
        {"full_name", m_fullName->text()},
        {"email", m_email->text()},
        {"password", m_password->text()},
    });
    if (Database::ok(response))
        accept();
    else
        m_message->setText(response["message"].toString());
}
