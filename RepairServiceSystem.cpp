#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <list>
#include <set>
#include <map>
#include <queue>
#include <stack>
#include <algorithm>
#include <stdexcept>
#include <cstdlib>
using namespace std;

const int MAX = 15;  
const char *STATUS[8] = {"Received", "Diagnosed", "Awaiting Approval", "In Repair",
                         "Testing", "Ready", "Delivered", "Cancelled"};
double sumRec(const double *a, int n);

string readLine(const string &msg) {
    cout << msg;
    string s;
    if (!getline(cin, s)) throw runtime_error("Input ended");
    if (!s.empty() && s[s.size() - 1] == '\r') s.erase(s.size() - 1);
    return s;
}
string readText(const string &msg) {
    while (true) {
        string s = readLine(msg);
        if (s.find_first_not_of(" \t") == string::npos) cout << "Error: this field cannot be blank\n";
        else if (s.find('|') != string::npos) cout << "Error: the | symbol is not allowed\n";
        else return s;
    }
}
double readNum(const string &msg, double lo = 0, double hi = 1000000) {  
    while (true) {
        stringstream in(readText(msg));
        double v; char extra;
        if (in >> v && !(in >> extra) && v >= lo && v <= hi) return v;
        cout << "Error: enter a number from " << lo << " to " << static_cast<long>(hi) << "\n";
    }
}
int readInt(const string &msg, int lo = 1, int hi = 9999) {
    while (true) {
        double v = readNum(msg, lo, hi);
        if (v == static_cast<int>(v)) return static_cast<int>(v);
        cout << "Error: enter a whole number\n";
    }
}
string readDate(const string &msg) {
    while (true) {
        string s = readText(msg);
        bool ok = s.size() == 10 && s[4] == '-' && s[7] == '-';
        for (int i = 0; ok && i < 10; i++)
            if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9')) ok = false;
        if (ok) {
            int y = atoi(s.substr(0, 4).c_str()), m = atoi(s.substr(5, 2).c_str()), d = atoi(s.substr(8, 2).c_str());
            int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) days[1] = 29;
            if (y >= 2000 && m >= 1 && m <= 12 && d >= 1 && d <= days[m - 1]) return s;
        }
        cout << "Error: enter a real date as YYYY-MM-DD\n";
    }
}
inline string lower(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = static_cast<char>(tolower(s[i]));
    return s;
}

string code(char letter, int id) {
    stringstream s; s << letter << id;
    return s.str();
}
int readId(const string &msg, char letter) {
    while (true) {
        string s = readText(msg + " (" + letter + " + number): ");
        if (s.size() >= 2 && s.size() <= 5 && toupper(s[0]) == letter &&
            s.find_first_not_of("0123456789", 1) == string::npos && atoi(s.c_str() + 1) > 0)
            return atoi(s.c_str() + 1);
        cout << "Error: ID must be " << letter << " followed by a number, like " << letter << "101\n";
    }
}

class Archive {
public:
    virtual void io(int &v) = 0;
    virtual void io(double &v) = 0;    
    virtual void io(string &v) = 0;
    virtual ~Archive() {}
};
class TextArchive : public Archive {
    fstream &f; bool saving;
public:
    TextArchive(fstream &file, bool s) : f(file), saving(s) {}
    void io(string &v) {
        if (saving) f << v << '|';
        else if (!getline(f, v, '|')) throw runtime_error("Text file is damaged");
    }
    void io(int &v) {
        if (saving) f << v << '|';
        else { string s; io(s); v = atoi(s.c_str()); }
    }
    void io(double &v) {
        if (saving) f << v << '|';
        else { string s; io(s); v = atof(s.c_str()); }
    }
};
class BinaryArchive : public Archive {
    fstream &f; bool saving;
    void raw(char *p, int n) {
        if (saving) f.write(p, n); else f.read(p, n);
        if (!f) throw runtime_error("Binary file read/write failed");
    }
public:
    BinaryArchive(fstream &file, bool s) : f(file), saving(s) {}
    void io(int &v) { raw(reinterpret_cast<char *>(&v), sizeof v); }
    void io(double &v) { raw(reinterpret_cast<char *>(&v), sizeof v); }
    void io(string &v) {
        int n = static_cast<int>(v.size());
        io(n);
        if (n < 0 || n > 1000) throw runtime_error("Binary file is damaged");
        if (!saving) v.resize(n);
        if (n > 0) raw(&v[0], n);
    }
};

class Record {                   
protected:
    int id;
public:
    static int made;               
    Record() : id(0) { made++; }
    Record(int id) : id(id) { made++; }
    Record(const Record &o) : id(o.id) {}
    virtual ~Record() {}
    int getId() const { return this->id; }
    static int totalMade() { return made; }
    virtual void show() const = 0;
    virtual void io(Archive &a) { a.io(id); }
};
int Record::made = 0;

struct Item { string type, model, serial, issue, intake, accessories, condition; };

class Customer : public Record {
public:
    string name, phone;
    Item item;
    Customer() {}
    Customer(int id) : Record(id) {}
    void show() const {
        cout << "Customer " << code('C', id) << ": " << name << ", " << phone << "\n  Item: " << item.type << " " << item.model
             << ", Serial " << item.serial << "\n  Issue: " << item.issue << "\n  Intake: " << item.intake
             << ", Accessories: " << item.accessories << ", Condition: " << item.condition << "\n";
    }
    void io(Archive &a) {
        Record::io(a); a.io(name); a.io(phone); a.io(item.type); a.io(item.model); a.io(item.serial);
        a.io(item.issue); a.io(item.intake); a.io(item.accessories); a.io(item.condition);
    }
};
class Technician : public Record {
public:
    string name, skill;
    int capacity, load;
    Technician() : capacity(0), load(0) {}
    Technician(int id) : Record(id), capacity(0), load(0) {}
    void show() const {
        cout << "Technician " << code('T', id) << ": " << name << ", Skill " << skill << ", Workload " << load << "/" << capacity
             << (load < capacity ? " (Available)" : " (Busy)") << "\n";
    }
    void io(Archive &a) { Record::io(a); a.io(name); a.io(skill); a.io(capacity); a.io(load); }
};
class Part : public Record {
    int reorder;                       
public:
    string name;
    int qty;
    double cost;
    Part() : reorder(0), qty(0), cost(0) {}
    Part(int id) : Record(id), reorder(0), qty(0), cost(0) {}
    void setReorder(int level) { reorder = level; }
    friend bool lowStock(const Part &p);    
    Part &operator-=(int n) {                
        if (n > qty) throw invalid_argument("Not enough stock");
        qty -= n; return *this;
    }
    void show() const {
        cout << "Part " << code('P', id) << ": " << name << ", Qty " << qty << ", Cost " << cost << ", Reorder level " << reorder << "\n";
    }
    void io(Archive &a) { Record::io(a); a.io(name); a.io(qty); a.io(reorder); a.io(cost); }
};
bool lowStock(const Part &p) { return p.qty <= p.reorder; }

class Job : public Record {
public:
    int custId, techId, priority, status, approved, billed;
    string issue, due, remarks, diagnosis, receiver;
    double labour, partsEstimate, other, partsCost, paid;
    Job() : custId(0), techId(0), priority(1), status(0), approved(0), billed(0),
            labour(0), partsEstimate(0), other(0), partsCost(0), paid(0) {}
    Job(int id) : Record(id), custId(0), techId(0), priority(1), status(0), approved(0), billed(0),
                  labour(0), partsEstimate(0), other(0), partsCost(0), paid(0) {}
    bool isOpen() const { return status < 6; }
    bool operator<(const Job &o) const { return priority < o.priority; }  
    void show() const {
        cout << "Job " << code('J', id) << ": Customer " << code('C', custId) << ", Priority " << priority << ", Due " << due
             << ", Status " << STATUS[status] << ", Technician " << (techId ? code('T', techId) : string("Not assigned")) << "\n  Issue: " << issue << "\n";
    }
    void io(Archive &a) {
        Record::io(a); a.io(custId); a.io(techId); a.io(priority); a.io(status); a.io(approved); a.io(billed);
        a.io(issue); a.io(due); a.io(remarks); a.io(diagnosis); a.io(receiver);
        a.io(labour); a.io(partsEstimate); a.io(other); a.io(partsCost); a.io(paid);
    }
};
double total(const Job &j) { return j.labour + j.partsCost + j.other; }

struct Usage {
    int jobId, partId, qty;
    double amount;
    void io(Archive &a) { a.io(jobId); a.io(partId); a.io(qty); a.io(amount); }
};


template <class T> string kind() { return "Record"; }
template <> string kind<Customer>() { return "Customer"; }    
template <> string kind<Technician>() { return "Technician"; }
template <> string kind<Part>() { return "Part"; }
template <> string kind<Job>() { return "Job"; }

template <class T> char prefix() { return kind<T>()[0]; }  

template <class T> class Table {      
public:
    vector<T> v;
    T *find(int id) {
        for (size_t i = 0; i < v.size(); i++)
            if (v[i].getId() == id) return &v[i];
        return 0;
    }
    int newId() {
        if (v.size() >= MAX) throw length_error(kind<T>() + " list is full (maximum 15)");
        int id = readId("Enter new " + kind<T>() + " ID", prefix<T>());
        if (find(id)) throw invalid_argument("Duplicate " + kind<T>() + " ID rejected");
        return id;
    }
    T &need() {
        T *p = find(readId("Enter " + kind<T>() + " ID", prefix<T>()));
        if (!p) throw invalid_argument(kind<T>() + " not found");
        return *p;
    }
    void io(Archive &a) {
        int n = static_cast<int>(v.size());
        a.io(n);
        if (n < 0 || n > MAX) throw runtime_error("Data file is damaged");
        v.resize(n);
        for (int i = 0; i < n; i++) v[i].io(a);
    }
};

Table<Customer> customers;
Table<Technician> techs;
Table<Part> parts;
Table<Job> jobs;
vector<Usage> usages;


void addCustomer() {
    Customer c(customers.newId());
    c.name = readText("Customer name: ");
    while (true) {
        c.phone = readText("Phone (10 digits): ");
        if (c.phone.size() == 10 && c.phone.find_first_not_of("0123456789") == string::npos) break;
        cout << "Error: phone must have 10 digits\n";
    }
    c.item.type = readText("Item type (e.g. Laptop): ");
    c.item.model = readText("Brand/Model: ");
    c.item.serial = readText("Serial number: ");
    set<string> serials;
    for (size_t i = 0; i < customers.v.size(); i++) serials.insert(lower(customers.v[i].item.serial));
    if (serials.count(lower(c.item.serial))) throw invalid_argument("Duplicate serial number rejected");
    c.item.issue = readText("Reported issue: ");
    c.item.intake = readDate("Intake date (YYYY-MM-DD): ");
    c.item.accessories = readText("Accessories received (or None): ");
    c.item.condition = readText("Initial condition: ");
    customers.v.push_back(c);
    cout << "Customer registered with ID " << code('C', c.getId()) << "\n";
}
void addTechnician() {
    Technician t(techs.newId());
    t.name = readText("Technician name: ");
    t.skill = readText("Skill (item type, e.g. Laptop): ");
    t.capacity = readInt("Maximum jobs at a time (1-5): ", 1, 5);
    techs.v.push_back(t);
    cout << "Technician added\n";
}
void addPart() {
    Part p(parts.newId());
    p.name = readText("Part name: ");
    p.qty = readInt("Quantity (0-1000): ", 0, 1000);
    p.cost = readNum("Cost of one part: ");
    p.setReorder(readInt("Reorder level (0-1000): ", 0, 1000));
    parts.v.push_back(p);
    cout << "Part added\n";
}
void createJob() {
    Job j(jobs.newId());
    Customer &c = customers.need();
    j.custId = c.getId();
    for (size_t i = 0; i < jobs.v.size(); i++)
        if (jobs.v[i].custId == j.custId && jobs.v[i].isOpen())
            throw invalid_argument("This item already has an open job");
    j.issue = readText("Issue description: ");
    j.priority = readInt("Priority (1=High 2=Medium 3=Low): ", 1, 3);
    j.due = readDate("Estimated completion date (YYYY-MM-DD): ");
    if (j.due < c.item.intake) throw invalid_argument("Completion date is before intake date");
    j.remarks = readText("Inspection remarks: ");
    jobs.v.push_back(j);
    cout << "Job card created. Status: Received\n";
}
void diagnose() {
    Job &j = jobs.need();
    if (j.status != 0) throw logic_error("Only a Received job can be diagnosed");
    j.diagnosis = readText("Diagnosis: ");
    j.labour = readNum("Labour cost: ");
    j.partsEstimate = readNum("Estimated parts cost: ");
    j.status = 1;
    cout << "Status: Diagnosed. Estimate = " << j.labour + j.partsEstimate << "\n";
}
void assignTech() {
    Job &j = jobs.need();
    if (!j.isOpen() || j.status >= 4) throw logic_error("Cannot assign a technician at this stage");
    if (j.techId) throw logic_error("A technician is already assigned");
    Technician &t = techs.need();
    Customer *c = customers.find(j.custId);
    if (!c) throw runtime_error("Customer record is missing");
    if (lower(t.skill) != lower(c->item.type)) throw invalid_argument("Technician skill does not match item type");
    if (t.load >= t.capacity) throw invalid_argument("Technician has no free capacity");
    j.techId = t.getId();
    t.load++;
    cout << "Technician assigned. Workload " << t.load << "/" << t.capacity << "\n";
}
void updateStatus() {
    Job &j = jobs.need();
    cout << "Current status: " << STATUS[j.status] << "\n";
    cout << "2=Awaiting Approval 3=In Repair 4=Testing 5=Ready\n";
    int s = readInt("Enter new status number: ", 0, 7);
    if (s != j.status + 1 || s < 2 || s > 5) throw logic_error("Status change not allowed");
    if (s == 3) {
        if (!j.techId) throw logic_error("Assign a technician first");
        j.approved = readInt("Customer approved? (1=Yes 0=No): ", 0, 1);
        if (!j.approved) throw logic_error("Repair cannot start without approval");
    }
    j.status = s;
    cout << "Status updated to " << STATUS[s] << "\n";
}
void useParts() {
    Job &j = jobs.need();
    if (j.status != 3) throw logic_error("Parts can be used only when status is In Repair");
    Part &p = parts.need();
    if (usages.size() >= MAX) throw length_error("Usage list is full (maximum 15)");
    cout << "Available quantity: " << p.qty << "\n";
    int n = readInt("Quantity to use: ", 1, 1000);
    if (n > p.qty) throw invalid_argument("Requested quantity is more than available");
    if (!readInt("Confirm usage? (1=Yes 0=No): ", 0, 1)) { cout << "Stock not changed\n"; return; }
    p -= n;
    Usage u = {j.getId(), p.getId(), n, n * p.cost};
    usages.push_back(u);
    j.partsCost += u.amount;
    cout << "Parts recorded. Stock left: " << p.qty << (lowStock(p) ? " (REORDER)" : "") << "\n";
}
void freeTech(Job &j) {
    Technician *t = techs.find(j.techId);
    if (t && t->load > 0) t->load--;
}
void billing() {
    Job &j = jobs.need();
    if (j.status == 6) throw logic_error("Duplicate: this job is already paid and delivered");
    if (j.status != 5) throw logic_error("Job must be Ready before billing");
    if (!j.billed) {
        j.other = readNum("Other charges: ");
        j.billed = 1;
    }
    double balance = total(j) - j.paid;
    cout << "----- INVOICE -----\nLabour: " << j.labour << "\nParts: " << j.partsCost << "\nOther: " << j.other
         << "\nTotal: " << total(j) << "\nPaid: " << j.paid << "\nBalance: " << balance << "\n";
    if (balance > 0.001) {
        double pay = readNum("Payment amount: ", 0, balance);
        j.paid += pay;
        balance -= pay;
        cout << "Outstanding balance: " << balance << "\n";
    }
    if (balance <= 0.001) {
        j.receiver = readText("Delivery acknowledged by (name): ");
        j.status = 6;
        freeTech(j);
        cout << "Item Delivered\n";
    }
}
void searchModify() {
    cout << "\n--- SEARCH / MODIFY ---\n"
         << "1. Search customer\n"
         << "2. Search job\n"
         << "3. Change phone\n"
         << "4. Change part quantity and cost\n"
         << "5. Show all\n";
    int c = readInt("Enter choice (1-5): ", 1, 5);
    if (c == 1) customers.need().show();
    else if (c == 2) jobs.need().show();
    else if (c == 3) {
        Customer &x = customers.need();
        string p = readText("New phone (10 digits): ");
        if (p.size() != 10 || p.find_first_not_of("0123456789") != string::npos) throw invalid_argument("Invalid phone");
        x.phone = p;
        cout << "Updated\n"; x.show();
    } else if (c == 4) {
        Part &p = parts.need();
        p.qty = readInt("New quantity (0-1000): ", 0, 1000);
        p.cost = readNum("New cost: ");
        cout << "Updated\n"; p.show();
    } else {
        list<const Record *> all;     
        for (size_t i = 0; i < customers.v.size(); i++) all.push_back(&customers.v[i]);
        for (size_t i = 0; i < techs.v.size(); i++) all.push_back(&techs.v[i]);
        for (size_t i = 0; i < parts.v.size(); i++) all.push_back(&parts.v[i]);
        for (size_t i = 0; i < jobs.v.size(); i++) all.push_back(&jobs.v[i]);
        if (all.empty()) cout << "No records found\n";
        for (list<const Record *>::iterator it = all.begin(); it != all.end(); ++it) (*it)->show();
        cout << "Record objects created in this run: " << Record::totalMade() << "\n";
    }
}
void cancelJob() {
    Job &j = jobs.need();
    if (j.status >= 4 || j.paid > 0) throw logic_error("This job cannot be cancelled");
    stack<size_t> undo;                   
    for (size_t i = 0; i < usages.size(); i++)
        if (usages[i].jobId == j.getId()) undo.push(i);
    while (!undo.empty()) {
        size_t i = undo.top(); undo.pop();
        Part *p = parts.find(usages[i].partId);
        if (p) p->qty += usages[i].qty;
        usages.erase(usages.begin() + i);
    }
    freeTech(j);
    j.partsCost = 0;
    j.status = 7;
    cout << "Job cancelled. Stock and workload restored\n";
}
bool byStatus(const Job &j, const string &k) { return j.status == atoi(k.c_str()); }
bool byPriority(const Job &j, const string &k) { return j.priority == atoi(k.c_str()); }
bool byDue(const Job &j, const string &k) { return j.due == k; }
bool dueBefore(const Job &a, const Job &b) { return a.due < b.due; }
bool idBefore(const Job &a, const Job &b) { return a.getId() < b.getId(); }

void filterSort() {
    cout << "\n--- FILTER / SORT JOBS ---\n"
         << "1. Filter by status\n"
         << "2. Filter by priority\n"
         << "3. Filter by due date\n"
         << "4. Sort by priority\n"
         << "5. Sort by date\n"
         << "6. Sort by job ID\n";
    int c = readInt("Enter choice (1-6): ", 1, 6);
    vector<Job> out;
    if (c <= 3) {
        bool (*match)(const Job &, const string &) = c == 1 ? byStatus : c == 2 ? byPriority : byDue;   
        string key;
        if (c == 1) {
            for (const char **p = STATUS; p < STATUS + 8; ++p) cout << (p - STATUS) << "=" << *p << "  ";   
            stringstream s; s << readInt("\nStatus number: ", 0, 7); key = s.str();
        } else if (c == 2) {
            stringstream s; s << readInt("Priority (1-3): ", 1, 3); key = s.str();
        } else key = readDate("Due date (YYYY-MM-DD): ");
        for (size_t i = 0; i < jobs.v.size(); i++)
            if (match(jobs.v[i], key)) out.push_back(jobs.v[i]);
    } else {
        out = jobs.v;                  
        if (c == 4) stable_sort(out.begin(), out.end());
        else sort(out.begin(), out.end(), c == 5 ? dueBefore : idBefore);
    }
    if (out.empty()) cout << "No matching records\n";
    for (size_t i = 0; i < out.size(); i++) out[i].show();
}

double sumRec(const double *a, int n) { return n == 0 ? 0 : a[n - 1] + sumRec(a, n - 1); } 
bool lessLoad(const Technician &a, const Technician &b) { return a.load < b.load; }
bool isDelivered(const Job &j) { return j.status == 6; }

void reports() {
    cout << "\n--- REPORTS ---\n"
         << "1. Open jobs\n"
         << "2. Delayed jobs\n"
         << "3. Technician workload\n"
         << "4. Parts usage\n"
         << "5. Revenue\n"
         << "6. Customer history\n"
         << "7. Low stock\n"
         << "8. Waiting queue\n"
         << "9. Summary\n";
    int c = readInt("Enter choice (1-9): ", 1, 9), found = 0;
    if (c == 1 || c == 2) {
        string today = c == 2 ? readDate("Today's date (YYYY-MM-DD): ") : "";
        for (size_t i = 0; i < jobs.v.size(); i++)
            if (jobs.v[i].isOpen() && (c == 1 || jobs.v[i].due < today)) { jobs.v[i].show(); found++; }
    } else if (c == 3) {
        for (size_t i = 0; i < techs.v.size(); i++) { techs.v[i].show(); found++; }
        if (found) cout << "Busiest: " << max_element(techs.v.begin(), techs.v.end(), lessLoad)->name << "\n";
    } else if (c == 4) {
        map<int, int> used;
        for (size_t i = 0; i < usages.size(); i++) used[usages[i].partId] += usages[i].qty;
        for (map<int, int>::iterator it = used.begin(); it != used.end(); ++it, found++)
            cout << "Part " << code('P', it->first) << " used: " << it->second << "\n";
    } else if (c == 5) {
        int n = static_cast<int>(jobs.v.size());
        double *amount = new double[n];      
        for (int i = 0; i < n; i++) amount[i] = jobs.v[i].paid;
        cout << "Delivered jobs: " << count_if(jobs.v.begin(), jobs.v.end(), isDelivered)
             << "\nRevenue collected: " << sumRec(amount, n) << "\n";
        delete[] amount;
        found = n;
    } else if (c == 6) {
        Customer &x = customers.need();
        x.show();
        for (size_t i = 0; i < jobs.v.size(); i++)
            if (jobs.v[i].custId == x.getId()) { jobs.v[i].show(); found++; }
    } else if (c == 7) {
        for (size_t i = 0; i < parts.v.size(); i++)
            if (lowStock(parts.v[i])) { parts.v[i].show(); found++; }
    } else if (c == 8) {
        queue<int> waiting;               
        for (size_t i = 0; i < jobs.v.size(); i++)
            if (jobs.v[i].isOpen() && !jobs.v[i].techId) waiting.push(jobs.v[i].getId());
        for (; !waiting.empty(); waiting.pop())
            cout << ++found << ". Job " << code('J', waiting.front()) << "\n";
    } else {
        int table[3][8] = {{0}};           
        for (size_t i = 0; i < jobs.v.size(); i++) table[jobs.v[i].priority - 1][jobs.v[i].status]++;
        cout << "Customers " << customers.v.size() << ", Technicians " << techs.v.size() << ", Parts " << parts.v.size()
             << ", Jobs " << jobs.v.size() << "\n";
        for (int p = 0; p < 3; p++)
            for (int s = 0; s < 8; s++)
                if (table[p][s]) cout << "Priority " << p + 1 << " - " << STATUS[s] << ": " << table[p][s] << "\n";
        found = static_cast<int>(jobs.v.size());
    }
    if (!found) cout << "No records found\n";
}

void transfer(Archive &a) {
    customers.io(a); techs.io(a); parts.io(a); jobs.io(a);
    int n = static_cast<int>(usages.size());
    a.io(n);
    if (n < 0 || n > MAX) throw runtime_error("Data file is damaged");
    usages.resize(n);
    for (int i = 0; i < n; i++) usages[i].io(a);
}
void openFile(const string &name, bool saving, bool binary) {
    ios::openmode mode = saving ? (ios::out | ios::trunc) : ios::in;
    if (binary) mode |= ios::binary;
    fstream f(name.c_str(), mode);
    if (!f) throw runtime_error("Cannot open file " + name);
    TextArchive t(f, saving);
    BinaryArchive b(f, saving);
    Archive *a = binary ? static_cast<Archive *>(&b) : &t;
    if (saving) { f.precision(12); transfer(*a); if (!f) throw runtime_error("Writing failed"); return; }
    
    Table<Customer> c = customers; Table<Technician> te = techs; Table<Part> p = parts;
    Table<Job> j = jobs; vector<Usage> u = usages;
    try { transfer(*a); }
    catch (...) {
        customers = c; techs = te; parts = p; jobs = j; usages = u;
        throw;                        
    }
}
void saveLoad() {
    cout << "\n--- SAVE / LOAD ---\n"
         << "1. Save\n"
         << "2. Load text file\n"
         << "3. Load binary file\n"
         << "4. Load any other file\n";
    int c = readInt("Enter choice (1-4): ", 1, 4);
    if (c == 1) {
        openFile("repair.txt", true, false);
        openFile("repair.bin", true, true);
        cout << "Saved to repair.txt and repair.bin\n";
        return;
    }
    if (c == 2) openFile("repair.txt", false, false);
    else if (c == 3) openFile("repair.bin", false, true);
    else openFile(readText("File name: "), false, false);
    cout << "Data loaded: " << customers.v.size() << " customers, " << jobs.v.size() << " jobs\n";
}

int main() {
    void (*action[14])() = {addCustomer, addTechnician, addPart, createJob, diagnose, assignTech, updateStatus,
                            useParts, billing, searchModify, cancelJob, filterSort, reports, saveLoad};
    try {
        while (true) {
            cout << "\n===== REPAIR SERVICE SYSTEM =====\n"
                 << " 1. Register Customer and Item\n 2. Add Technician\n 3. Add Spare Part\n 4. Create Job Card\n"
                 << " 5. Record Diagnosis\n 6. Assign Technician\n 7. Update Job Status\n 8. Use Spare Parts\n"
                 << " 9. Bill, Payment and Delivery\n10. Search / Modify\n11. Cancel Job\n12. Filter / Sort Jobs\n"
                 << "13. Reports\n14. Save / Load\n15. Exit\n";
            int c = readInt("Enter choice (1-15): ", 1, 15);
            if (c == 15) break;
            try { action[c - 1](); }
            catch (const exception &e) {
                if (!cin) throw;
                cout << "Error: " << e.what() << "\n";
            }
        }
        cout << "Thank you\n";
    } catch (const exception &e) {
        cout << "\nProgram closed: " << e.what() << "\n";
    }
    return 0;
}
