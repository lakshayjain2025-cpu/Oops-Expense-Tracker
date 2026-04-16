#include <iostream>
#include <string>
#include <iomanip>
using namespace std;

const int MAX = 100;

struct Expense {
    string date, category, description;
    float amount;
};

struct Budget {
    string category;
    float limit;
};

Expense expenses[MAX];
Budget budgets[MAX];
int expCount = 0, budCount = 0;

float getBudgetLimit(string cat) {
    for (int i = 0; i < budCount; i++)
        if (budgets[i].category == cat) return budgets[i].limit;
    return 0;
}

float totalByCategory(string cat) {
    float total = 0;
    for (int i = 0; i < expCount; i++)
        if (expenses[i].category == cat) total += expenses[i].amount;
    return total;
}

void addExpense() {
    if (expCount >= MAX) { cout << "Expense limit reached.\n"; return; }
    Expense e;
    cout << "Date (DD/MM/YYYY): "; getline(cin, e.date);
    cout << "Category: ";          getline(cin, e.category);
    cout << "Description: ";       getline(cin, e.description);
    cout << "Amount: ";            cin >> e.amount; cin.ignore();
    expenses[expCount++] = e;
    cout << "Expense added!\n";

    float limit = getBudgetLimit(e.category);
    if (limit > 0) {
        float total = totalByCategory(e.category);
        if (total > limit)
            cout << "** ALERT: " << e.category << " budget exceeded! Spent Rs."
                 << total << " / Limit Rs." << limit << " **\n";
    }
}

void viewAll() {
    if (expCount == 0) { cout << "No expenses yet.\n"; return; }
    cout << "\n" << string(60, '-') << "\n";
    cout << left << setw(12) << "Date" << setw(15) << "Category"
         << setw(20) << "Description" << "Amount\n";
    cout << string(60, '-') << "\n";
    for (int i = 0; i < expCount; i++)
        cout << left << setw(12) << expenses[i].date << setw(15) << expenses[i].category
             << setw(20) << expenses[i].description << "Rs." << expenses[i].amount << "\n";
    cout << string(60, '-') << "\n";
}

void filterByCategory() {
    string cat;
    cout << "Enter category: "; getline(cin, cat);
    bool found = false;
    for (int i = 0; i < expCount; i++)
        if (expenses[i].category == cat) {
            cout << left << setw(12) << expenses[i].date << setw(20) << expenses[i].description
                 << "Rs." << expenses[i].amount << "\n";
            found = true;
        }
    if (!found) cout << "No expenses found.\n";
}

void showTotals() {
    cout << "\n--- Category Totals ---\n";
    string seen[MAX]; int seenCount = 0;
    for (int i = 0; i < expCount; i++) {
        bool already = false;
        for (int j = 0; j < seenCount; j++)
            if (seen[j] == expenses[i].category) { already = true; break; }
        if (already) continue;
        seen[seenCount++] = expenses[i].category;
        float total = totalByCategory(expenses[i].category);
        cout << left << setw(15) << expenses[i].category << "Rs." << total;
        float limit = getBudgetLimit(expenses[i].category);
        if (limit > 0 && total > limit) cout << "  ** OVER BUDGET **";
        cout << "\n";
    }
}

void setBudget() {
    if (budCount >= MAX) { cout << "Budget limit reached.\n"; return; }
    string cat; float limit;
    cout << "Category: ";           getline(cin, cat);
    cout << "Budget limit (Rs.): "; cin >> limit; cin.ignore();
    for (int i = 0; i < budCount; i++)
        if (budgets[i].category == cat) { budgets[i].limit = limit; cout << "Budget updated.\n"; return; }
    budgets[budCount++] = {cat, limit};
    cout << "Budget set for " << cat << ": Rs." << limit << "\n";
}

void viewBudgets() {
    if (budCount == 0) { cout << "No budgets set.\n"; return; }
    cout << "\n--- Budgets ---\n";
    for (int i = 0; i < budCount; i++)
        cout << left << setw(15) << budgets[i].category << "Rs." << budgets[i].limit << "\n";
}

int main() {
    string name;
    cout << "Enter your name: "; getline(cin, name);
    cout << "Welcome, " << name << "!\n";

    int choice;
    do {
        cout << "\n===== EXPENSE TRACKER =====\n";
        cout << "1. Add Expense\n";
        cout << "2. View All Expenses\n";
        cout << "3. Filter by Category\n";
        cout << "4. Show Category Totals\n";
        cout << "5. Set Budget\n";
        cout << "6. View Budgets\n";
        cout << "0. Exit\n";
        cout << "Choice: ";
        cin >> choice; cin.ignore();

        if      (choice == 1) addExpense();
        else if (choice == 2) viewAll();
        else if (choice == 3) filterByCategory();
        else if (choice == 4) showTotals();
        else if (choice == 5) setBudget();
        else if (choice == 6) viewBudgets();
        else if (choice != 0) cout << "Invalid choice.\n";

    } while (choice != 0);

    cout << "Goodbye!\n";
    return 0;
}
