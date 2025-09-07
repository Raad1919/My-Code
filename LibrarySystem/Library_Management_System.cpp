#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>
#include <functional>
#include <sys/stat.h>
#include <cctype>

using namespace std;

class Util {
public:
    static bool fileExists(const string& path) {
        struct stat buffer{};
        return (stat(path.c_str(), &buffer) == 0);
    }

    static string trim(string s) {
        auto notSpace = [](int ch){ return !isspace(ch); };
        s.erase(s.begin(), find_if(s.begin(), s.end(), notSpace));
        s.erase(find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
        return s;
    }

    static string toLowerStr(string s) {
        transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c){ return std::tolower(c); });
        return s;
    }

    static bool safeGetField(stringstream& ss, string& out, char delim = ';') {
        if (!getline(ss, out, delim)) {
            out.clear();
            return false;
        }
        out = trim(out);
        if (!out.empty() && out.front()=='"' && out.back()=='"' && out.size()>=2) {
            out = out.substr(1, out.size()-2);
        }
        return true;
    }

    static int safe_stoi(const string& s) {
        try { return s.empty() ? 0 : stoi(s); }
        catch (...) { return 0; }
    }

    static double safe_stod(const string& s) {
        try { return s.empty() ? 0.0 : stod(s); }
        catch (...) { return 0.0; }
    }
};

struct User {
    string username;
    string password_hash;
    string phone;
    string role;
};

static const string USERS_CSV = "users.csv";

string hashPassword(const string& pw) {
    size_t h = std::hash<string>{}(pw);
    std::ostringstream os;
    os << std::hex << h;
    return os.str();
}

void ensureUsersCsv() {
    if (!Util::fileExists(USERS_CSV)) {
        ofstream f(USERS_CSV);
        if (f.is_open()) {
            f << "username;password_hash;phone;role\n";
            f.close();
        } else {
            cerr << "Error: cannot create " << USERS_CSV << "\n";
        }
    }
}

vector<User> loadUsers() {
    vector<User> users;
    ifstream f(USERS_CSV);
    if (!f.is_open()) {
        cerr << "Error: cannot open " << USERS_CSV << "\n";
        return users;
    }
    string line;
    getline(f, line);
    while (getline(f, line)) {
        if (Util::trim(line).empty()) continue;
        stringstream ss(line);
        User u;
        Util::safeGetField(ss, u.username);
        Util::safeGetField(ss, u.password_hash);
        Util::safeGetField(ss, u.phone);
        Util::safeGetField(ss, u.role);
        u.role = Util::toLowerStr(u.role);
        if (!u.username.empty()) users.push_back(u);
    }
    f.close();
    return users;
}

bool usernameExists(const vector<User>& users, const string& uname) {
    string key = Util::toLowerStr(uname);
    for (const auto& u : users) {
        if (Util::toLowerStr(u.username) == key) return true;
    }
    return false;
}

bool appendUser(const User& u) {
    ofstream f(USERS_CSV, ios::app);
    if (!f.is_open()) {
        cerr << "Error: cannot open " << USERS_CSV << " for append\n";
        return false;
    }
    f << u.username << ';' << u.password_hash << ';' << u.phone << ';' << u.role << "\n";
    f.close();
    return true;
}

void doRegister() {
    vector<User> users = loadUsers();

    cout << "\n=== Register ===\n";
    string uname, pw, phone;
    int roleChoice = 0;

    cout << "Username: ";
    getline(cin, uname);
    uname = Util::trim(uname);

    if (uname.empty()) {
        cout << "Username cannot be empty.\n";
        return;
    }
    if (usernameExists(users, uname)) {
        cout << "This username already exists. Choose another.\n";
        return;
    }

    cout << "Password: ";
    getline(cin, pw);
    if (pw.empty()) {
        cout << "Password cannot be empty.\n";
        return;
    }

    cout << "Phone number: ";
    getline(cin, phone);
    phone = Util::trim(phone);

    cout << "Choose role:\n";
    cout << "1) Normal User\n";
    cout << "2) Admin\n";
    cout << "Enter choice: ";
    if (!(cin >> roleChoice)) {
        cout << "Invalid input.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    string roleStr = (roleChoice == 2) ? "admin" : "user";

    User u;
    u.username = uname;
    u.password_hash = hashPassword(pw);
    u.phone = phone;
    u.role = roleStr;

    if (appendUser(u)) {
        cout << "Registered successfully as " << u.role << ".\n";
    } else {
        cout << "Failed to save registration.\n";
    }
}

bool doLogin(string& outUser, string& outRole) {
    vector<User> users = loadUsers();
    cout << "\n=== Login ===\n";
    string uname, pw;
    cout << "Username: ";
    getline(cin, uname);
    cout << "Password: ";
    getline(cin, pw);

    string unameKey = Util::toLowerStr(Util::trim(uname));
    string pwHash   = hashPassword(pw);

    for (const auto& u : users) {
        if (Util::toLowerStr(u.username) == unameKey && u.password_hash == pwHash) {
            outUser = u.username;
            outRole = Util::toLowerStr(u.role);
            cout << "Login successful. Role: " << outRole << "\n";
            return true;
        }
    }
    cout << "Login failed. Check username or password.\n";
    return false;
}

struct Book {
    int index;
    string ISBN10;
    string title;
    string brand;
    double rating;
    string type;
    string genre;
    bool renting = false;
};

struct Rental {
    int book_index;
    bool rented_status;
    string renter_username;
    string rental_date;
};

class Library {
private:
    vector<Book> books;
    vector<Rental> rentals;
    string filename;
    string rentals_filename;

    int getNextIndex() const {
        if (books.empty()) return 1;
        int maxIdx = 0;
        for (const auto& b : books) {
            if (b.index > maxIdx) maxIdx = b.index;
        }
        return maxIdx + 1;
    }

    void ensureRentalsCSV() {
        if (!Util::fileExists(rentals_filename)) {
            ofstream f(rentals_filename);
            if (f.is_open()) {
                f << "book_index;rented_status;renter_username;rental_date\n";
                f.close();
            } else {
                cerr << "Error: cannot create " << rentals_filename << "\n";
            }
        }
    }

    void loadRentals() {
        rentals.clear();
        ifstream file(rentals_filename);
        if (!file.is_open()) return;

        string line;
        getline(file, line);
        while (getline(file, line)) {
            if (Util::trim(line).empty()) continue;
            stringstream ss(line);
            Rental r;
            string token;
            
            getline(ss, token, ';'); r.book_index = Util::safe_stoi(token);
            getline(ss, token, ';'); r.rented_status = (token == "1" || Util::toLowerStr(token) == "true");
            getline(ss, r.renter_username, ';');
            getline(ss, r.rental_date, ';');
            
            rentals.push_back(r);
        }
        file.close();

        for (auto& book : books) {
            book.renting = false;
            for (const auto& rental : rentals) {
                if (rental.book_index == book.index && rental.rented_status) {
                    book.renting = true;
                    break;
                }
            }
        }
    }

    void saveRentals() {
        ofstream file(rentals_filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open " << rentals_filename << " for writing.\n";
            return;
        }
        
        file << "book_index;rented_status;renter_username;rental_date\n";
        for (const auto& r : rentals) {
            file << r.book_index << ';'
                 << (r.rented_status ? "1" : "0") << ';'
                 << r.renter_username << ';'
                 << r.rental_date << '\n';
        }
        file.close();
    }

    void updateRentalStatus(int book_index, bool rented, const string& username = "") {
        for (auto& rental : rentals) {
            if (rental.book_index == book_index) {
                rental.rented_status = rented;
                if (rented) {
                    rental.renter_username = username;
                    rental.rental_date = "2025-01-01";
                } else {
                    rental.renter_username = "";
                    rental.rental_date = "";
                }
                saveRentals();
                return;
            }
        }
        
        Rental newRental;
        newRental.book_index = book_index;
        newRental.rented_status = rented;
        newRental.renter_username = rented ? username : "";
        newRental.rental_date = rented ? "2025-01-01" : "";
        rentals.push_back(newRental);
        saveRentals();
    }

public:
    Library(const string& file) : filename(file), rentals_filename("rentals.csv") {
        ensureRentalsCSV();
    }

    void loadFromCSV() {
        ifstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << endl;
            return;
        }

        string line;
        getline(file, line);

        while (getline(file, line)) {
            if (Util::trim(line).empty()) continue;
            stringstream ss(line);
            string token;
            Book b;

            getline(ss, token, ';');
            b.index = Util::safe_stoi(token);

            getline(ss, b.ISBN10, ';');
            getline(ss, b.title,  ';');
            getline(ss, b.brand,  ';');

            getline(ss, token, ';');
            b.rating = Util::safe_stod(token);

            getline(ss, b.type,  ';');
            getline(ss, b.genre, ';');

            books.push_back(b);
        }
        file.close();

        loadRentals();
    }

    void displayBooks() const {
        cout << "\nList of Books:\n";
        for (const auto& b : books) {
            cout << b.index << " | "
                 << b.ISBN10 << " | "
                 << b.title << " | "
                 << b.brand << " | "
                 << b.rating << " | "
                 << b.type << " | "
                 << b.genre << " | "
                 << (b.renting ? "Rented" : "Available")
                 << '\n';
        }
    }

    void searchByISBN(const string& isbn) const {
        cout << "\nSearching by ISBN...\n";
        string key = Util::toLowerStr(isbn);
        for (const auto& b : books) {
            if (Util::toLowerStr(b.ISBN10) == key) {
                cout << "Found: " << b.title << " by " << b.brand
                     << " (Rating: " << b.rating << ") "
                     << "[" << (b.renting ? "Rented" : "Available") << "]\n";
                return;
            }
        }
        cout << "Book with ISBN " << isbn << " not found.\n";
    }

    void searchByTitle(const string& keyword) const {
        cout << "\nSearching for books containing \"" << keyword << "\" in title...\n";
        string key = Util::toLowerStr(keyword);
        bool found = false;
        for (const auto& b : books) {
            if (Util::toLowerStr(b.title).find(key) != string::npos) {
                cout << b.index << " | " << b.title
                     << " | " << b.brand
                     << " | " << b.rating
                     << " | " << (b.renting ? "Rented" : "Available")
                     << '\n';
                found = true;
            }
        }
        if (!found) {
            cout << "No books found with that title keyword.\n";
        }
    }

    void searchByType(const string& keyword) const {
        cout << "\nSearching for books with type containing \"" << keyword << "\"...\n";
        string key = Util::toLowerStr(keyword);
        bool found = false;
        for (const auto& b : books) {
            if (Util::toLowerStr(b.type).find(key) != string::npos) {
                cout << b.index << " | " << b.title << " | " << b.brand
                     << " | " << b.type << " | " << b.genre 
                     << " | " << (b.renting ? "Rented" : "Available") << '\n';
                found = true;
            }
        }
        if (!found) cout << "No books found with that Type.\n";
    }

    void searchByGenre(const string& keyword) const {
        cout << "\nSearching for books with genre containing \"" << keyword << "\"...\n";
        string key = Util::toLowerStr(keyword);
        bool found = false;
        for (const auto& b : books) {
            if (Util::toLowerStr(b.genre).find(key) != string::npos) {
                cout << b.index << " | " << b.title << " | " << b.brand
                     << " | " << b.type << " | " << b.genre
                     << " | " << (b.renting ? "Rented" : "Available") << '\n';
                found = true;
            }
        }
        if (!found) cout << "No books found with that Genre.\n";
    }

    void searchByAuthor(const string& keyword) const {
        cout << "\nSearching for books with author containing \"" << keyword << "\"...\n";
        string key = Util::toLowerStr(keyword);
        bool found = false;
        for (const auto& b : books) {
            if (Util::toLowerStr(b.brand).find(key) != string::npos) {
                cout << b.index << " | " << b.title << " | " << b.brand
                     << " | " << b.type << " | " << b.genre
                     << " | " << (b.renting ? "Rented" : "Available") << '\n';
                found = true;
            }
        }
        if (!found) cout << "No books found with that Author.\n";
    }

    void searchCombined(const string& author, const string& genre) const {
        cout << "\nSearching for books with author \"" << author << "\" and genre \"" << genre << "\"...\n";
        string keyAuthor = Util::toLowerStr(author);
        string keyGenre  = Util::toLowerStr(genre);
        bool found = false;
        for (const auto& b : books) {
            if (Util::toLowerStr(b.brand).find(keyAuthor) != string::npos &&
                Util::toLowerStr(b.genre).find(keyGenre) != string::npos) {
                cout << b.index << " | " << b.title << " | " << b.brand
                     << " | " << b.type << " | " << b.genre
                     << " | " << (b.renting ? "Rented" : "Available") << '\n';
                found = true;
            }
        }
        if (!found) cout << "No books found matching both Author and Genre.\n";
    }

    void addBook() {
        Book b;
        b.index = getNextIndex();

        cout << "Enter Info for book:\n";
        cout << "ISBN10: ";
        getline(cin, b.ISBN10);
        cout << "Title: ";
        getline(cin, b.title);
        cout << "Brand: ";
        getline(cin, b.brand);
        cout << "Rating: ";
        cin >> b.rating;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Type: ";
        getline(cin, b.type);
        cout << "Genre: ";
        getline(cin, b.genre);
        b.renting = false;

        books.push_back(b);

        ofstream file(filename, ios::app);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << " for writing.\n";
            return;
        }
        file << b.index << ';'
             << b.ISBN10 << ';'
             << b.title << ';'
             << b.brand << ';'
             << b.rating << ';'
             << b.type << ';'
             << b.genre << '\n';
        file.close();

        cout << "Book added and saved to file.\n";
    }

    void rentBook() {
        int id;
        string username;
        cout << "Enter book index to rent: ";
        cin >> id;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        
        cout << "Enter your username: ";
        getline(cin, username);

        for (auto& b : books) {
            if (b.index == id) {
                if (b.renting) {
                    cout << "Sorry, this book is already rented.\n";
                } else {
                    b.renting = true;
                    updateRentalStatus(id, true, username);
                    cout << "You have successfully rented \"" << b.title << "\".\n";
                }
                return;
            }
        }
        cout << "Book not found.\n";
    }

    void returnBook() {
        int id;
        cout << "Enter book index to return: ";
        cin >> id;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        for (auto& b : books) {
            if (b.index == id) {
                if (!b.renting) {
                    cout << "This book was not rented.\n";
                } else {
                    b.renting = false;
                    updateRentalStatus(id, false);
                    cout << "You have successfully returned \"" << b.title << "\".\n";
                }
                return;
            }
        }
        cout << "Book not found.\n";
    }

    void displayRentals() const {
        cout << "\n=== Current Rentals ===\n";
        bool hasRentals = false;
        for (const auto& r : rentals) {
            if (r.rented_status) {
                cout << r.book_index << " | " 
                     << (r.rented_status ? "Rented" : "Available") << " | "
                     << r.renter_username << " | "
                     << r.rental_date << "\n";
                hasRentals = true;
            }
        }
        if (!hasRentals) {
            cout << "No books are currently rented.\n";
        }
    }

    void editBook() {
        int bookIndex;
        cout << "Enter book index to edit: ";
        if (!(cin >> bookIndex)) {
            cout << "Invalid input.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        bool found = false;
        for (auto& b : books) {
            if (b.index == bookIndex) {
                found = true;
                cout << "\nEditing book: " << b.title << " by " << b.brand << "\n";

                string input;

                cout << "New Title (leave blank to keep \"" << b.title << "\"): ";
                getline(cin, input);
                if (!Util::trim(input).empty())
                    b.title = input;

                cout << "New Brand/Author (leave blank to keep \"" << b.brand << "\"): ";
                getline(cin, input);
                if (!Util::trim(input).empty())
                    b.brand = input;

                cout << "New Rating (0-5, leave blank to keep " << b.rating << "): ";
                getline(cin, input);
                if (!Util::trim(input).empty()) {
                    try {
                        double r = stod(input);
                        if (r >= 0.0 && r <= 5.0)
                            b.rating = r;
                        else
                            cout << "Invalid rating. Keeping old value.\n";
                    } catch (...) {
                        cout << "Invalid input. Keeping old rating.\n";
                    }
                }

                cout << "New Type (leave blank to keep \"" << b.type << "\"): ";
                getline(cin, input);
                if (!Util::trim(input).empty())
                    b.type = input;

                cout << "New Genre (leave blank to keep \"" << b.genre << "\"): ";
                getline(cin, input);
                if (!Util::trim(input).empty())
                    b.genre = input;

                cout << "Book updated successfully.\n";
                break;
            }
        }

        if (!found) {
            cout << "No book found with index: " << bookIndex << "\n";
            return;
        }

        ofstream file(filename);
        if (!file.is_open()) {
            cerr << "Error: Cannot open file " << filename << " for writing.\n";
            return;
        }

        file << "index;ISBN10;title;brand;rating;type;genre\n";

        for (const auto& b : books) {
            file << b.index << ';'
                 << b.ISBN10 << ';'
                 << b.title << ';'
                 << b.brand << ';'
                 << b.rating << ';'
                 << b.type << ';'
                 << b.genre << '\n';
        }

        file.close();
    }
};

void runLibraryConsole(const string& role) {
    string filename = "Amazon_books_selected_semicolon.csv";
    Library lib(filename);
    lib.loadFromCSV();

    cout << "\n[Role: " << role << "] Library Console\n";
    int choice;
    do {
        cout << "\n========== Library Console ==========\n";
        cout << "1. Show all books\n";
        cout << "2. Search by ISBN\n";
        cout << "3. Search by Title\n";
        cout << "4. Search by Type\n";
        cout << "5. Search by Genre\n";
        cout << "6. Search by Author\n";
        cout << "7. Search by Author + Genre\n";
        
        if (role == "user" || role == "admin") {
            cout << "8. Rent a Book\n";
            cout << "9. Return a Book\n";
        }
        
        if (role == "admin") {
            cout << "10. Add a Book\n";
            cout << "11. View All Rentals\n";
            cout << "12. Update or Edit a book\n";
        }
        
        cout << "0. Exit to Main Menu\n";
        cout << "Enter your choice: ";
        
        if (!(cin >> choice)) {
            cout << "Invalid input.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 1) {
            lib.displayBooks();
        } else if (choice == 2) {
            string isbn;
            cout << "Enter ISBN to search: ";
            getline(cin, isbn);
            lib.searchByISBN(isbn);
        } else if (choice == 3) {
            string keyword;
            cout << "Enter title keyword: ";
            getline(cin, keyword);
            lib.searchByTitle(keyword);
        } else if (choice == 4) {
            string keyword;
            cout << "Enter type: ";
            getline(cin, keyword);
            lib.searchByType(keyword);
        } else if (choice == 5) {
            string keyword;
            cout << "Enter genre: ";
            getline(cin, keyword);
            lib.searchByGenre(keyword);
        } else if (choice == 6) {
            string keyword;
            cout << "Enter author: ";
            getline(cin, keyword);
            lib.searchByAuthor(keyword);
        } else if (choice == 7) {
            string a, g;
            cout << "Enter author: ";
            getline(cin, a);
            cout << "Enter genre: ";
            getline(cin, g);
            lib.searchCombined(a, g);
        } else if (choice == 8 && (role == "user" || role == "admin")) {
            lib.rentBook();
        } else if (choice == 9 && (role == "user" || role == "admin")) {
            lib.returnBook();
        } else if (choice == 10 && role == "admin") {
            lib.addBook();
        } else if (choice == 11 && role == "admin") {
            lib.displayRentals();
        } else if (choice == 12 && role == "admin") {
            lib.editBook();
        } else if (choice == 0) {
            cout << "Leaving Library Console...\n";
        } else {
            cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 0);
}

int main() {
    ensureUsersCsv();

    while (true) {
        cout << "\n========== Welcome ==========\n";
        cout << "1) Register\n";
        cout << "2) Login\n";
        cout << "3) Continue as Guest\n";
        cout << "4) Exit\n";
        cout << "Enter choice: ";

        int choice = 0;
        if (!(cin >> choice)) {
            cout << "Invalid input. Try again.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 1) {
            doRegister();
        } else if (choice == 2) {
            string user, role;
            if (doLogin(user, role)) {
                runLibraryConsole(role);
            }
        } else if (choice == 3) {
            cout << "Guest mode. Role: guest\n";
            runLibraryConsole("guest");
        } else if (choice == 4) {
            cout << "Goodbye.\n";
            break;
        } else {
            cout << "Invalid choice. Try again.\n";
        }
    }

    return 0;
}