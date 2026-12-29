#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>

#define MAX_CUSTOMERS 100
#define MAX_TRANSACTIONS 200
#define NAME_LEN 60
#define ADDRESS_LEN 120
#define PHONE_LEN 20
#define EMAIL_LEN 80
#define DATE_LEN 11
#define ACCOUNT_LEN 17
#define PIN_LEN 5
#define DATA_FILE "customersDetails.dat"

typedef struct {
char transactionID[10];
char type[12];
double amount;
double balanceAfter;
char dateTime[25];
} Transaction;

typedef struct {
char name[NAME_LEN];
char address[ADDRESS_LEN];
char phone[PHONE_LEN];
char email[EMAIL_LEN];
char dateOfBirth[DATE_LEN];
char accountType[12];
char accountNumber[ACCOUNT_LEN];
char pin[PIN_LEN];
char openingDate[DATE_LEN];
double balance;
int transactionCount;
Transaction transactions[MAX_TRANSACTIONS];
} Customer;

Customer customers[MAX_CUSTOMERS];
int customerCount = 0;
unsigned long transactionCounter = 1;

/* ---------- Input and utility functions ---------- */

void readLine(const char *prompt, char *buffer, size_t size)
{
int ch;
printf("%s", prompt);

if (fgets(buffer, (int)size, stdin) == NULL) {
buffer[0] = '\0';
return;
}

buffer[strcspn(buffer, "\n")] = '\0';

/* Clear remaining input if the line was longer than the buffer. */
if (strchr(buffer, '\0') == buffer + size - 1) {
while ((ch = getchar()) != '\n' && ch != EOF) {
/* discard */
}
}
}

int readInt(const char *prompt)
{
char line[100];
char *end;
long value;

for (;;) {
readLine(prompt, line, sizeof(line));
errno = 0;
value = strtol(line, &end, 10);

while (isspace((unsigned char)*end)) {
end++;
}

if (line[0] != '\0' && *end == '\0' &&
errno != ERANGE && value >= -2147483647L &&
value <= 2147483647L) {
return (int)value;
}

printf("Invalid input. Please enter a whole number.\n");
}
}

double readPositiveAmount(const char *prompt)
{
char line[100];
char *end;
double value;

for (;;) {
readLine(prompt, line, sizeof(line));
errno = 0;
value = strtod(line, &end);

while (isspace((unsigned char)*end)) {
end++;
}

if (line[0] != '\0' && *end == '\0' &&
errno != ERANGE && value > 0.0 && value < 1000000000000.0) {
return value;
}

printf("Enter a valid amount greater than zero.\n");
}
}

void currentDate(char *buffer, size_t size)
{
time_t now = time(NULL);
struct tm *tmInfo = localtime(&now);

if (tmInfo != NULL) {
strftime(buffer, size, "%d/%m/%Y", tmInfo);
} else {
snprintf(buffer, size, "01/01/1970");
}
}

void currentDateTime(char *buffer, size_t size)
{
time_t now = time(NULL);
struct tm *tmInfo = localtime(&now);

if (tmInfo != NULL) {
strftime(buffer, size, "%d/%m/%Y %H:%M:%S", tmInfo);
} else {
snprintf(buffer, size, "Unknown");
}
}

int validDate(const char *date)
{
int day, month, year;
char extra;

if (sscanf(date, "%d/%d/%d%c", &day, &month, &year, &extra) != 3) {
return 0;
}

if (year < 1900 || year > 2100 || month < 1 || month > 12 ||
day < 1 || day > 31) {
return 0;
}

if (month == 4 || month == 6 || month == 9 || month == 11) {
return day <= 30;
}

if (month == 2) {
int leap = (year % 400 == 0) ||
(year % 4 == 0 && year % 100 != 0);
return day <= (leap ? 29 : 28);
}

return 1;
}

void readDate(const char *prompt, char *date)
{
for (;;) {
readLine(prompt, date, DATE_LEN);
if (validDate(date)) {
return;
}
printf("Invalid date. Use DD/MM/YYYY format.\n");
}
}

int readAccountType(char *type)
{
int choice;

printf("\nAccount Type\n");
printf("1. Savings Account\n");
printf("2. Current Account\n");
choice = readInt("Select account type: ");

if (choice == 1) {
strcpy(type, "Savings");
return 1;
}
if (choice == 2) {
strcpy(type, "Current");
return 1;
}

printf("Invalid account type.\n");
return 0;
}

int findCustomerIndex(const char *accountNumber)
{
int i;
for (i = 0; i < customerCount; i++) {
if (strcmp(customers[i].accountNumber, accountNumber) == 0) {
return i;
}
}
return -1;
}

int authenticateCustomer(void)
{
char accountNumber[ACCOUNT_LEN];
char pin[30];
int index;

readLine("Enter 16-digit account number: ",
accountNumber, sizeof(accountNumber));

index = findCustomerIndex(accountNumber);
if (index == -1) {
printf("Account not found.\n");
return -1;
}

readLine("Enter 4-digit PIN: ", pin, sizeof(pin));

if (strcmp(customers[index].pin, pin) != 0) {
printf("Incorrect PIN. Authentication denied.\n");
return -1;
}

return index;
}

void generateAccountNumber(char *accountNumber)
{
int attempt;
int i;

for (attempt = 0; attempt < 1000; attempt++) {
accountNumber[0] = (char)('1' + rand() % 9);
for (i = 1; i < 16; i++) {
accountNumber[i] = (char)('0' + rand() % 10);
}
accountNumber[16] = '\0';

if (findCustomerIndex(accountNumber) == -1) {
return;
}
}

/* Extremely unlikely fallback: time plus random digits. */
snprintf(accountNumber, ACCOUNT_LEN, "%015lu",
(unsigned long)time(NULL) % 1000000000000000UL);
accountNumber[15] = (char)('0' + rand() % 10);
accountNumber[16] = '\0';
}

void generatePIN(char *pin)
{
int value = rand() % 10000;
pin[0] = (char)('0' + (value / 1000) % 10);
pin[1] = (char)('0' + (value / 100) % 10);
pin[2] = (char)('0' + (value / 10) % 10);
pin[3] = (char)('0' + value % 10);
pin[4] = '\0';
}

void addTransaction(Customer *customer, const char *type, double amount)
{
Transaction *t;

if (customer->transactionCount >= MAX_TRANSACTIONS) {
printf("Transaction history is full. No new record was added.\n");
return;
}

t = &customer->transactions[customer->transactionCount];

snprintf(t->transactionID, sizeof(t->transactionID),
"%09lu", transactionCounter++);
snprintf(t->type, sizeof(t->type), "%s", type);
t->amount = amount;
t->balanceAfter = customer->balance;
currentDateTime(t->dateTime, sizeof(t->dateTime));

customer->transactionCount++;
}

/* ---------- File handling ---------- */

void saveData(void)
{
FILE *fp = fopen(DATA_FILE, "wb");

if (fp == NULL) {
printf("Error: Unable to save data file.\n");
return;
}

if (fwrite(&customerCount, sizeof(customerCount), 1, fp) != 1 ||
fwrite(customers, sizeof(Customer), (size_t)customerCount, fp)
!= (size_t)customerCount ||
fwrite(&transactionCounter, sizeof(transactionCounter), 1, fp) != 1) {
printf("Error while writing data.\n");
fclose(fp);
return;
}

fclose(fp);
printf("Account details saved successfully.\n");
}

void loadData(void)
{
FILE *fp = fopen(DATA_FILE, "rb");
int storedCount = 0;

if (fp == NULL) {
/* First run: no saved file exists yet. */
return;
}

if (fread(&storedCount, sizeof(storedCount), 1, fp) != 1 ||
storedCount < 0 || storedCount > MAX_CUSTOMERS) {
printf("Saved data is invalid. Starting with an empty database.\n");
fclose(fp);
return;
}

if (fread(customers, sizeof(Customer), (size_t)storedCount, fp)
!= (size_t)storedCount) {
printf("Could not read all saved customer records.\n");
customerCount = 0;
fclose(fp);
return;
}

customerCount = storedCount;

if (fread(&transactionCounter, sizeof(transactionCounter), 1, fp) != 1) {
transactionCounter = 1;
}

fclose(fp);

/* Basic bounds check for records loaded from the file. */
{
int i;
for (i = 0; i < customerCount; i++) {
if (customers[i].transactionCount < 0 ||
customers[i].transactionCount > MAX_TRANSACTIONS) {
customers[i].transactionCount = 0;
}
}
}

printf("%d customer record(s) loaded.\n", customerCount);
}

/* ---------- Account operations ---------- */

void createAccount(void)
{
Customer *c;
char confirm;

if (customerCount >= MAX_CUSTOMERS) {
printf("Maximum customer limit reached.\n");
return;
}

c = &customers[customerCount];
memset(c, 0, sizeof(Customer));

printf("\n========== CREATE NEW ACCOUNT ==========\n");
readLine("Enter customer name: ", c->name, sizeof(c->name));
readLine("Enter residential address: ", c->address, sizeof(c->address));
readLine("Enter contact number: ", c->phone, sizeof(c->phone));
readLine("Enter email address: ", c->email, sizeof(c->email));

if (!readAccountType(c->accountType)) {
printf("Account creation cancelled.\n");
return;
}

readDate("Enter date of birth (DD/MM/YYYY): ", c->dateOfBirth);

printf("Minimum opening balance is Rs. 2000.\n");
do {
c->balance = readPositiveAmount("Enter initial deposit: Rs. ");
if (c->balance < 2000.0) {
printf("Initial deposit must be at least Rs. 2000.\n");
}
} while (c->balance < 2000.0);

generateAccountNumber(c->accountNumber);
generatePIN(c->pin);
currentDate(c->openingDate, sizeof(c->openingDate));
c->transactionCount = 0;

customerCount++;
addTransaction(c, "Deposit", c->balance);

printf("\nAccount created successfully!\n");
printf("----------------------------------------\n");
printf("Customer Name : %s\n", c->name);
printf("Account Number: %s\n", c->accountNumber);
printf("Account PIN   : %s\n", c->pin);
printf("Account Type  : %s\n", c->accountType);
printf("Balance       : Rs. %.2f\n", c->balance);
printf("Opening Date  : %s\n", c->openingDate);
printf("----------------------------------------\n");
printf("Keep the generated account number and PIN private.\n");

printf("Save this account now? (Y/N): ");
if (scanf(" %c", &confirm) != 1) {
confirm = 'N';
}
while (getchar() != '\n' && !feof(stdin)) {
/* clear input */
}
if (toupper((unsigned char)confirm) == 'Y') {
saveData();
}
}

void updateAccount(void)
{
int index, choice;
char newType[12];

printf("\n========== UPDATE ACCOUNT DETAILS ==========\n");
index = authenticateCustomer();
if (index == -1) {
return;
}

for (;;) {
printf("\n1. Update Customer Name\n");
printf("2. Update Address\n");
printf("3. Update Phone Number\n");
printf("4. Update Email\n");
printf("5. Update Date of Birth\n");
printf("6. Update Account Type\n");
printf("0. Return to Main Menu\n");

choice = readInt("Enter your choice: ");

switch (choice) {
case 1:
readLine("Enter new name: ", customers[index].name,
sizeof(customers[index].name));
printf("Name updated successfully.\n");
break;
case 2:
readLine("Enter new address: ", customers[index].address,
sizeof(customers[index].address));
printf("Address updated successfully.\n");
break;
case 3:
readLine("Enter new phone number: ", customers[index].phone,
sizeof(customers[index].phone));
printf("Phone number updated successfully.\n");
break;
case 4:
readLine("Enter new email: ", customers[index].email,
sizeof(customers[index].email));
printf("Email updated successfully.\n");
break;
case 5:
readDate("Enter new date of birth (DD/MM/YYYY): ",
customers[index].dateOfBirth);
printf("Date of birth updated successfully.\n");
break;
case 6:
if (readAccountType(newType)) {
strcpy(customers[index].accountType, newType);
printf("Account type updated successfully.\n");
}
break;
case 0:
return;
default:
printf("Invalid choice.\n");
}
}
}

void deleteAccount(void)
{
int index, i;
char confirm;

printf("\n========== DELETE ACCOUNT ==========\n");
index = authenticateCustomer();
if (index == -1) {
return;
}

printf("\nAccount Number: %s\n", customers[index].accountNumber);
printf("Customer Name : %s\n", customers[index].name);
printf("Balance       : Rs. %.2f\n", customers[index].balance);
printf("Delete this account? (Y/N): ");

if (scanf(" %c", &confirm) != 1) {
confirm = 'N';
}
while (getchar() != '\n' && !feof(stdin)) {
/* clear input */
}

if (toupper((unsigned char)confirm) != 'Y') {
printf("Account deletion cancelled.\n");
return;
}

for (i = index; i < customerCount - 1; i++) {
customers[i] = customers[i + 1];
}

customerCount--;
memset(&customers[customerCount], 0, sizeof(Customer));
printf("Account and its transaction history deleted.\n");
saveData();
}

void displayCustomer(const Customer *c)
{
printf("\n========== ACCOUNT DETAILS ==========\n");
printf("Account Number   : %s\n", c->accountNumber);
printf("Customer Name    : %s\n", c->name);
printf("Account Type     : %s\n", c->accountType);
printf("Available Balance: Rs. %.2f\n", c->balance);
printf("Date of Birth    : %s\n", c->dateOfBirth);
printf("Contact Number   : %s\n", c->phone);
printf("Email Address    : %s\n", c->email);
printf("Residential Addr : %s\n", c->address);
printf("Account Open Date: %s\n", c->openingDate);
printf("PIN              : **** (masked)\n");
printf("=====================================\n");
}

void viewAccountDetails(void)
{
int index;

printf("\n========== VIEW ACCOUNT DETAILS ==========\n");
index = authenticateCustomer();
if (index != -1) {
displayCustomer(&customers[index]);
}
}

void depositMoney(void)
{
int index;
double amount;

printf("\n========== DEPOSIT MONEY ==========\n");
index = authenticateCustomer();
if (index == -1) {
return;
}

amount = readPositiveAmount("Enter deposit amount: Rs. ");
customers[index].balance += amount;
addTransaction(&customers[index], "Deposit", amount);

printf("Deposit successful.\n");
printf("Updated balance: Rs. %.2f\n", customers[index].balance);
}

void withdrawMoney(void)
{
int index;
double amount;

printf("\n========== WITHDRAW MONEY ==========\n");
index = authenticateCustomer();
if (index == -1) {
return;
}

amount = readPositiveAmount("Enter withdrawal amount: Rs. ");

if (amount > customers[index].balance) {
printf("Insufficient balance. Available balance: Rs. %.2f\n",
customers[index].balance);
return;
}

customers[index].balance -= amount;
addTransaction(&customers[index], "Withdrawal", amount);

printf("Withdrawal successful.\n");
printf("Remaining balance: Rs. %.2f\n", customers[index].balance);
}

void viewAllAccounts(void)
{
int i;

printf("\n========== ALL CUSTOMER ACCOUNTS ==========\n");

if (customerCount == 0) {
printf("No customer records available.\n");
return;
}

printf("%-17s %-20s %-12s %-14s %-15s\n",
"Account Number", "Customer Name", "Type", "Balance", "Phone");
printf("----------------------------------------------------------------------------\n");

for (i = 0; i < customerCount; i++) {
printf("%-17s %-20.20s %-12s Rs.%-10.2f %-15s\n",
customers[i].accountNumber,
customers[i].name,
customers[i].accountType,
customers[i].balance,
customers[i].phone);
}

printf("----------------------------------------------------------------------------\n");
printf("Total accounts: %d\n", customerCount);
}

void transactionHistory(void)
{
int index, i;
Customer *c;

printf("\n========== TRANSACTION HISTORY ==========\n");
index = authenticateCustomer();
if (index == -1) {
return;
}

c = &customers[index];

if (c->transactionCount == 0) {
printf("No transactions available.\n");
return;
}

printf("%-12s %-12s %-14s %-14s %s\n",
"Trans. ID", "Type", "Amount", "Balance", "Date and Time");
printf("--------------------------------------------------------------------------\n");

for (i = 0; i < c->transactionCount; i++) {
Transaction *t = &c->transactions[i];
printf("%-12s %-12s Rs.%-10.2f Rs.%-10.2f %s\n",
t->transactionID, t->type, t->amount,
t->balanceAfter, t->dateTime);
}

printf("--------------------------------------------------------------------------\n");
}

/* ---------- Main menu ---------- */

void displayMainMenu(void)
{
printf("\n");
printf("+--------------------------------------+\n");
printf("|       BANKING MANAGEMENT SYSTEM      |\n");
printf("+--------------------------------------+\n");
printf("| 1. Create New Account                |\n");
printf("| 2. Update Account Details            |\n");
printf("| 3. Delete Account                    |\n");
printf("| 4. View An Account's Details         |\n");
printf("| 5. Deposit Money                     |\n");
printf("| 6. Withdraw Money                    |\n");
printf("| 7. View All Account Details          |\n");
printf("| 8. Transaction History               |\n");
printf("| 9. Save The Account Details           |\n");
printf("| 0. Exit                              |\n");
printf("+--------------------------------------+\n");
}

int main(void)
{
int choice;

srand((unsigned int)time(NULL));
loadData();

do {
displayMainMenu();
choice = readInt("Enter Your Choice: ");

switch (choice) {
case 1:
createAccount();
break;
case 2:
updateAccount();
break;
case 3:
deleteAccount();
break;
case 4:
viewAccountDetails();
break;
case 5:
depositMoney();
break;
case 6:
withdrawMoney();
break;
case 7:
viewAllAccounts();
break;
case 8:
transactionHistory();
break;
case 9:
saveData();
break;
case 0:
saveData();
printf("Thank you for using Banking Management System.\n");
printf("Application closed.\n");
break;
default:
printf("Invalid choice. Please select from 0 to 9.\n");
}

} while (choice != 0);

return 0;
}
