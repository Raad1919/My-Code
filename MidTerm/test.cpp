#include <iostream>
#include <vector>
using namespace std;

struct Book {
    int id;
    string title;
    string author;
    int totalCopies;
    int availableCopies;
};

int main() {
    vector<Book> books;

    // Add books directly
    books.push_back({1, "The Hobbit", "J.R.R. Tolkien", 5, 5});
    books.push_back({2, "1984", "George Orwell", 4, 3});

    // Access by field name
    for (auto &b : books) {
        cout << b.id << " | " << b.title 
             << " | " << b.author
             << " | Total: " << b.totalCopies
             << " | Available: " << b.availableCopies << endl;
    }

    // Example: borrow a book
    books[0].availableCopies--;
    cout << "\nAfter borrowing: " << books[0].title 
         << " → Available: " << books[0].availableCopies << endl;

    return 0;
}
