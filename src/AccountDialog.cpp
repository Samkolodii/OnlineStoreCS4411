#include "AccountDialog.h"

#include <QFormLayout>
#include <QPushButton>

AccountDialog::AccountDialog(Database* db, QWidget* parent) : QDialog(parent)
{
    m_db = db;

    setWindowTitle("My account");
    setMinimumWidth(360);

    // fill the form with what's currently saved
    QJsonObject account = m_db->account();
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

void AccountDialog::save()
{
    QString username = m_username->text().trimmed();
    if (username.isEmpty()) {
        m_message->setText("Username is required");
        return;
    }

    if (m_db->updateAccount(username, m_fullName->text(), m_email->text(),
                            m_newPassword->text(), m_currentPassword->text()))
        accept();
    else
        m_message->setText(m_db->lastError());
}
