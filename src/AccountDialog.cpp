#include "AccountDialog.h"

#include <QFormLayout>
#include <QPushButton>

AccountDialog::AccountDialog(Database* db, QWidget* parent) : QDialog(parent)
{

    //connecting the database
    m_db = db;


    //account title of the window
    setWindowTitle("My account");
    setMinimumWidth(360);

    //filler spots for the input of the data
    QJsonObject account = m_db->call("account_get")["data"].toObject();

    m_username = new QLineEdit(account["username"].toString());
    m_fullName = new QLineEdit(account["full_name"].toString());

    m_email = new QLineEdit(account["email"].toString());
    m_role = new QLabel(account["role"].toString());


    m_newPassword = new QLineEdit;
    m_newPassword->setEchoMode(QLineEdit::Password);
    m_newPassword->setPlaceholderText("Leave empty to keep");

    m_currentPassword = new QLineEdit;
    m_currentPassword->setEchoMode(QLineEdit::Password);
    m_currentPassword->setPlaceholderText("Required to save changes");
    m_message = new QLabel;

    QPushButton* saveButton = new QPushButton("Save changes");

    //ui of the Account window
    QFormLayout* layout = new QFormLayout(this);
    layout->addRow("Username", m_username);
    layout->addRow("Full name", m_fullName);
    layout->addRow("Email", m_email);
    layout->addRow("Account type", m_role);
    layout->addRow("New password", m_newPassword);
    layout->addRow("Current password", m_currentPassword);
    layout->addRow(saveButton);
    layout->addRow(m_message);

    connect(saveButton, &QPushButton::clicked, this, &AccountDialog::save);
}

//save the information via clicking save
void AccountDialog::save()
{
    QString username = m_username->text().trimmed();
    if (username.isEmpty()) {
        m_message->setText("Username is required");
        return;
    }

    QJsonObject response = m_db->call("account_update", {
        {"username", username},
        {"full_name", m_fullName->text()},
        {"email", m_email->text()},
        {"new_password", m_newPassword->text()},
        {"current_password", m_currentPassword->text()},
    });
    if (Database::ok(response))
        accept();
    else
        m_message->setText(response["message"].toString());
}
