#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <set>
#include <list>
#include <queue>
#include <stack>
#include <algorithm>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <memory>
#include <limits>
#include <cmath>
#include <ctime>
#include <cctype>
using namespace std;

const bool TEST_MODE = false;

const string PREFIX = TEST_MODE ? "test_" : "";
const string CUSTOMER_FILE = PREFIX + "customers.txt";
const string TECH_FILE = PREFIX + "technicians.txt";
const string PART_FILE = PREFIX + "parts.txt";
const string INVOICE_FILE = PREFIX + "Invoices.txt";
const string JOB_FILE = PREFIX + "jobs.txt";
const string USAGE_FILE = PREFIX + "usage.txt";
const string BINARY_FILE = "records.dat";
const int MAX_WORKLOAD = 3;
const int PRIORITY_COUNT = 3;
const int STATUS_COUNT = 8;

string clean(string s);
string trim(const string &s);
string lower(string s);
int dateKey(const string &d);
int todayKey();
int priorityRank(const string &p);

struct InputClosed {};

string clean(string s){
    for(char &c : s) if (c == '|') c = '/';
    return s;
}

string trim(const string &s){
    size_t a=s.find_first_not_of(" \t\r\n");
    if(a==string::npos) return "";
    size_t b=s.find_last_not_of(" \t\r\n");
    return s.substr(a, b-a+1);
}

string lower(string s){
    for(char &c : s) c=static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

inline double roundMoney(double x){ return round(x*100.0)/100.0; }

string inputLine(const string &message){
    if(!TEST_MODE) cout<<message;
    string s;
    if(!getline(cin, s)) throw InputClosed();
    return clean(trim(s));
}

string requiredInput(const string &message){
    string s=inputLine(message);
    if(s.empty()) throw runtime_error("This field is mandatory and cannot be blank");
    return s;
}

int readInt(const string &message, int low=0, int high = 1000000000){
    while(true){
        string s=inputLine(message);
        try {
            size_t p;
            int n=stoi(s, &p);
            if(p!=s.size() || n<low || n>high)
                throw invalid_argument("range");
            return n;
        } catch (const exception &){
            cout<<"Invalid number. Enter a value from "<<low<<" to "<<high<<".\n";
        }
    }
}

double readDouble(const string &message, double low=0){
    while(true){
        string s=inputLine(message);
        try{
            size_t p;
            double n=stod(s, &p);
            if(p!=s.size() || !isfinite(n) || n<low || n>10000000)
                throw invalid_argument("range");
            return roundMoney(n);
        } catch(const exception &){
            cout<<"Enter a valid amount from "<<low<<" to 10000000.\n";
        }
    }
}

int dateKey(const string &d){
    if(d.size()!=10 || d[2]!='-' || d[5]!='-') return 0;
    for(int i=0;i<10;i++)
        if(i!=2 && i!=5 && !isdigit(static_cast<unsigned char>(d[i]))) return 0;
    int day=stoi(d.substr(0,2)), month=stoi(d.substr(3,2)), year=stoi(d.substr(6,4));
    if(year<2000 || year>2100 || month<1 || month>12) return 0;
    int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if((year%4==0 && year%100!=0) || year%400==0) days[1]=29;
    if(day<1 || day>days[month-1]) return 0;
    return year*10000 + month*100 + day;
}

int todayKey(){
    time_t now=time(nullptr);
    tm *t=localtime(&now);
    return (t->tm_year+1900)*10000 + (t->tm_mon+1)*100 + t->tm_mday;
}

string readDate(const string &message){
    string d=requiredInput(message);
    if(!dateKey(d)) throw runtime_error("Invalid date. Use a real date as DD-MM-YYYY");
    return d;
}

int priorityRank(const string &p){
    if(p=="High") return 1;
    if(p=="Normal") return 2;
    return 3;
}

template <class T>
void showVector(const vector<T> &items){
    if(items.empty()) cout<<"No records found.\n";
    for(const auto &x : items)cout << x << '\n';
}

template <class T>
class RecordBox {
    vector<T> data;
public:
    void add(const T &x) {data.push_back(x); }
    int size() const { return static_cast<int>(data.size()); }
};

struct Customer {
    int id{};
    string name, phone, address;
};

struct Technician {
    int id{};
    string name, skill;
    bool available=true;
    int workload=0;
};

struct Part{
    int id{};
    string name;
    int quantity=0, reorder=0;
    double cost=0;
};

struct Job{
    int id{}, customerId{}, technicianId{};
    string itemType, brand, serial, issue, accessories, condition;
    string intakeDate, dueDate, diagnosis, remarks, priority, status;
    double labour=0, partsCost=0, estParts=0;
    bool approved=false;
};

struct PartUsage{
    int jobId{}, partId{}, quantity{};
    double unitCost=0;
    bool reversed=false;
};

PartUsage makeUsage(int jobId, int partId, int quantity, double unitCost, bool reversed){
    PartUsage u;
    u.jobId=jobId; u.partId=partId; u.quantity=quantity;
    u.unitCost=unitCost; u.reversed=reversed;
    return u;
}

bool isOpen(const Job &j){ return j.status!="Delivered" && j.status!="Cancelled"; }
bool isOverdue(const Job &j){ return isOpen(j) && dateKey(j.dueDate)<todayKey(); }

bool matchStatus(const Job &j, const string &v){ return lower(j.status)==lower(v); }
bool matchItem(const Job &j, const string &v){ return lower(j.itemType)==lower(v); }
bool matchDate(const Job &j, const string &v){ return j.intakeDate==v; }
bool matchPriority(const Job &j, const string &v){ return lower(j.priority)==lower(v); }
typedef bool (*JobFilter)(const Job &, const string &);

struct Invoice{
    int id{}, jobId{};
    double labour=0, parts=0, extra=0, paid=0;
    bool delivered=false;
    string acknowledgement;
    double total() const { return labour + parts + extra; }
    double balance() const{ return roundMoney(total() - paid); }
    bool operator<(const Invoice &other) const { return id < other.id; }
};

ostream& operator<<(ostream &out, const Invoice &i) {
    out<<"Invoice #" << i.id << " | Job #" << i.jobId
       <<" | Total: " << fixed << setprecision(2) << i.total()
       <<" | Paid: " << i.paid << " | Balance: " << i.balance();
    return out;
}

template <class T>
void printValue(const string &label, const T &value){
    cout << label << ": " << value << '\n';
}

template <>
void printValue<double>(const string &label, const double &value){
    cout << label << ": Rs. " << fixed << setprecision(2) << value << '\n';
}

class RevenueAccount {
    double received;
    double due;
    int entries;
    static int created;
public:
    RevenueAccount() : received(0), due(0), entries(0) { created++; }
    RevenueAccount(double received, double due)
        : received(received), due(due), entries(0) { created++; }
    RevenueAccount(const RevenueAccount &other)
        : received(other.received), due(other.due), entries(other.entries) { created++; }
    ~RevenueAccount() {}

    RevenueAccount& add(const Invoice &i){
        this->received += i.paid;
        this->due += i.balance();
        this->entries++;
        return *this;
    }
    static int accountsCreated() { return created; }
    friend void printRevenue(const RevenueAccount &account);
};

int RevenueAccount::created = 0;

void printRevenue(const RevenueAccount &account){
    cout << "Invoices counted: " << account.entries << '\n';
    printValue("Received", account.received);
    printValue("Outstanding", account.due);
}

void showRecord(const Customer &c){
    cout << "Customer #" << c.id << " | " << c.name << " | " << c.phone << '\n';
}
void showRecord(const Technician &t){
    cout << "Technician #" << t.id << " | " << t.name << " | " << t.skill << '\n';
}
void showRecord(const Part &p){
    cout << "Part #" << p.id << " | " << p.name << " | Qty: " << p.quantity << '\n';
}

class Service {
public:
    virtual string category() const=0;
    virtual ~Service() {}
};

class RepairService : public Service {
public:
    string category() const override { return "Repair service"; }
};

class ReportService : public Service {
public:
    string category() const override { return "Report service"; }
};

class RepairSystem {
    map<int, Customer> customers;
    map<int, Technician> technicians;
    map<int, Part> parts;
    map<int, Job> jobs;
    map<int, Invoice> invoices;
    queue<int> waitingJobs;
    stack<int> recentChanges;
    list<int> completejobs;
    set<int> usedinvoiceJobs;
    vector<PartUsage> usages;
    vector<string> missingFiles;
    int nextCustomer = 1, nexttech = 1, nextPart = 1, nextJob = 1, nextInvoice=1;

static vector<string> split(const string &s) {
    vector<string> v;
    string part;
    stringstream ss(s);
    while (getline(ss, part, '|')) v.push_back(part);
    if (!s.empty() && s.back()=='|') v.push_back("");
    return v;
}

static void openForWrite(ofstream &f, const string &name) {
    f.open(name.c_str());
    if (!f) throw runtime_error("Cannot write " + name);
    f << fixed << setprecision(2);
}

static void checkWrite(ofstream &f, const string &name) {
    f.flush();
    if (!f) throw runtime_error("Writing failed for " + name);
}

void saveCustomers() const{
    ofstream f;
    openForWrite(f, CUSTOMER_FILE);
    for (auto &p : customers){
        f << p.second.id << '|' << p.second.name << '|' << p.second.phone
          << '|' << p.second.address << '\n';
    }
    checkWrite(f, CUSTOMER_FILE);
}

void saveTechnicains() const {
    ofstream f;
    openForWrite(f, TECH_FILE);
    for (auto &p : technicians){
        f << p.second.id << '|'
          << p.second.name << '|'
          << p.second.skill << '|'
          << p.second.available << '|'
          << p.second.workload << '\n';
    }
    checkWrite(f, TECH_FILE);
}

void saveParts() const {
    ofstream f;
    openForWrite(f, PART_FILE);
    for (auto &p : parts){
        f << p.second.id << '|' <<p.second.name << '|' << p.second.quantity
          << '|' << p.second.reorder << '|' <<p.second.cost << '\n';
    }
    checkWrite(f, PART_FILE);
}

void saveJobs() const {
    ofstream f;
    openForWrite(f, JOB_FILE);
    for (auto &p : jobs) {
        const Job &j = p.second;
        f << j.id << '|' << j.customerId << '|' << j.technicianId << '|'
          << j.itemType << '|' << j.brand << '|' << j.serial << '|' << j.issue
          << '|' << j.accessories << '|' << j.condition << '|' << j.intakeDate
          << '|' << j.dueDate << '|' << j.diagnosis << '|' << j.remarks << '|'
          << j.priority << '|' << j.status << '|' << j.labour << '|'
          << j.partsCost << '|' << j.approved << '|' << j.estParts << '\n';
    }
    checkWrite(f, JOB_FILE);
}

void saveInvoices() const {
    ofstream f;
    openForWrite(f, INVOICE_FILE);
    for (auto &p : invoices) {
        const Invoice &i = p.second;
        f << i.id << '|' << i.jobId << '|' << i.labour << '|' << i.parts
          << '|' << i.extra << '|' << i.paid << '|' <<i.delivered
          << '|' << i.acknowledgement << '\n';
    }
    checkWrite(f, INVOICE_FILE);
}

void saveUsage() const {
    ofstream f;
    openForWrite(f, USAGE_FILE);
    for (auto &u : usages)
        f << u.jobId << '|' << u.partId << '|' << u.quantity << '|'
          << u.unitCost << '|' << u.reversed << '\n';
    checkWrite(f, USAGE_FILE);
}

void writeFiles() const {
    saveCustomers(); saveTechnicains(); saveParts(); saveJobs(); saveInvoices(); saveUsage();
}

void saveAll() const {
    if (!TEST_MODE) writeFiles();
}

template <class Handler>
void loadFile(const string &name, size_t fields, Handler handle) {
    ifstream f(name);
    if (!f) {
        missingFiles.push_back(name);
        return;
    }
    string line;
    int lineNo=0;
    bool damaged=false;
    while (getline(f, line)) {
        lineNo++;
        if (!line.empty() && line.back()=='\r') line.pop_back();
        if (line.empty()) continue;
        try {
            auto v = split(line);
            if (v.size() != fields) throw runtime_error("wrong number of fields");
            handle(v);
        } catch (const exception &) {
            damaged=true;
            cout << "Warning: skipped damaged line " << lineNo << " in " << name << '\n';
        }
    }
    if (damaged) {
        ifstream src(name, ios::binary);
        ofstream backup(name + ".bak", ios::binary);
        backup << src.rdbuf();
        cout << "Original file copied to " << name << ".bak\n";
    }
}

void loadAll(){
    if (TEST_MODE) return;
    readFiles();
    if (missingFiles.empty()) return;
    cout << "Notice: no saved file yet:";
    for (auto &name : missingFiles) cout << ' ' << name;
    cout << '\n';
}

void readFiles(){
    loadFile(CUSTOMER_FILE, 4, [this](const vector<string> &v){
        Customer c;
        c.id=stoi(v[0]); c.name=v[1]; c.phone=v[2]; c.address=v[3];
        customers[c.id]=c; nextCustomer=max(nextCustomer, c.id + 1);
    });
    loadFile(TECH_FILE, 5, [this](const vector<string> &v){
        Technician t;
        t.id=stoi(v[0]); t.name=v[1]; t.skill=v[2];
        t.available=stoi(v[3]) != 0; t.workload=stoi(v[4]);
        technicians[t.id] = t; nexttech = max(nexttech, t.id + 1);
    });
    loadFile(PART_FILE, 5, [this](const vector<string> &v){
        Part p;
        p.id=stoi(v[0]); p.name=v[1]; p.quantity=stoi(v[2]);
        p.reorder=stoi(v[3]); p.cost=stod(v[4]);
        parts[p.id] = p; nextPart = max(nextPart, p.id + 1);
    });
    loadFile(JOB_FILE, 19, [this](const vector<string> &v){
        Job j;
        j.id=stoi(v[0]); j.customerId=stoi(v[1]); j.technicianId=stoi(v[2]);
        j.itemType=v[3]; j.brand=v[4]; j.serial=v[5]; j.issue=v[6];
        j.accessories=v[7]; j.condition=v[8]; j.intakeDate=v[9]; j.dueDate=v[10];
        j.diagnosis=v[11]; j.remarks=v[12]; j.priority=v[13]; j.status=v[14];
        j.labour=stod(v[15]); j.partsCost=stod(v[16]); j.approved=stoi(v[17]) != 0;
        j.estParts=stod(v[18]);
        jobs[j.id]=j; nextJob=max(nextJob,j.id+1);
        if (j.status == "Delivered") completejobs.push_back(j.id);
    });
    loadFile(INVOICE_FILE, 8, [this](const vector<string> &v){
        Invoice i;
        i.id=stoi(v[0]); i.jobId=stoi(v[1]); i.labour=stod(v[2]);
        i.parts=stod(v[3]); i.extra=stod(v[4]); i.paid=stod(v[5]);
        i.delivered=stoi(v[6]) != 0; i.acknowledgement=v[7];
        invoices[i.id]=i; usedinvoiceJobs.insert(i.jobId);
        nextInvoice=max(nextInvoice,i.id+1);
    });
    loadFile(USAGE_FILE, 5, [this](const vector<string> &v){
        usages.push_back(makeUsage(stoi(v[0]), stoi(v[1]), stoi(v[2]), stod(v[3]), stoi(v[4]) != 0));
    });
    rebuildQueue();
}

void rebuildQueue() {
    waitingJobs = queue<int>();
    for (auto &p : jobs)
        if (p.second.status == "Received") waitingJobs.push(p.first);
}

void releaseTechnician(const Job &j) {
    auto it=technicians.find(j.technicianId);
    if (it!=technicians.end() && it->second.workload>0) it->second.workload--;
}

void persist() {
    try { saveAll();}
    catch (const exception &e) { cerr << "File error: " << e.what() << '\n';}
}

Customer& getCustomer(int id){
    auto it=customers.find(id);
    if (it==customers.end()) throw runtime_error("Customer ID not found");
    return it->second;
}
Job& getJob(int id){
    auto it=jobs.find(id);
    if (it==jobs.end()) throw runtime_error("Job ID not found");
    return it->second;
}

static string readPhone(const string &message){
    string phone=requiredInput(message);
    if (phone.size()!=10 || phone.find_first_not_of("0123456789")!=string::npos)
        throw runtime_error("Phone number must have exactly 10 digits");
    return phone;
}

void checkPhoneUnique(const string &phone, int ownId) const{
    for (auto &x:customers) if (x.first!=ownId && x.second.phone==phone)
        throw runtime_error("Phone number already registered");
}

void registerCustomer(){
    Customer c;
    c.name=requiredInput("Name (text): ");
    c.phone=readPhone("Phone (10 digits): ");
    checkPhoneUnique(c.phone, 0);
    c.address=requiredInput("Address (text): ");
    c.id=nextCustomer++;
    customers[c.id]=c; persist();
    cout<<"Customer registered. Customer ID: "<<c.id<<'\n';
}

void addTechnician(){
    Technician t;
    t.name=requiredInput("Name (text): ");
    t.skill=requiredInput("Skill (e.g. Laptop): ");
    for (auto &x:technicians)
        if (lower(x.second.name)==lower(t.name) && lower(x.second.skill)==lower(t.skill))
            throw runtime_error("This technician is already registered");
    t.id=nexttech++;
    technicians[t.id]=t; persist();
    cout<<"Technician added. ID: "<<t.id<< '\n';
}

void addPart() {
    Part p;
    p.name=requiredInput("Part name (text): ");
    for (auto &x:parts) if (lower(x.second.name)==lower(p.name))
        throw runtime_error("Part already exists with ID " + to_string(x.first));
    p.quantity=readInt("Quantity (0 or more): ");
    p.reorder=readInt("Reorder level (number): ");
    p.cost=readDouble("Unit cost (Rs): ");
    p.id=nextPart++;
    parts[p.id]=p; persist();
    cout<<"Part added. ID: "<<p.id << '\n';
}

void createJob() {
    Job j;
    j.customerId=readInt("Customer ID (number): ",1);
    getCustomer(j.customerId);
    j.itemType=requiredInput("Item (e.g. Laptop): ");
    j.brand=requiredInput("Brand (e.g. Dell): ");
    j.serial=requiredInput("Serial no (e.g. SN1): ");
    for (auto &x:jobs)
        if (isOpen(x.second) && lower(x.second.serial)==lower(j.serial))
            throw runtime_error("An active job already uses this serial number");
    j.issue=requiredInput("Issue (text): ");
    j.accessories=inputLine("Accessories (or Enter): ");
    j.condition=requiredInput("Condition (e.g. Good): ");
    j.intakeDate=readDate("Intake date (DD-MM-YYYY): ");
    if (dateKey(j.intakeDate)>todayKey())
        throw runtime_error("Intake date cannot be in the future");
    j.dueDate=readDate("Due date (DD-MM-YYYY): ");
    if (dateKey(j.dueDate)<dateKey(j.intakeDate))
        throw runtime_error("Completion date cannot be before intake date");
    string pr=lower(requiredInput("Priority (Low/Normal/High): "));
    if (pr=="low") j.priority="Low";
    else if (pr=="normal") j.priority="Normal";
    else if (pr=="high") j.priority="High";
    else throw runtime_error("Priority must be Low, Normal or High");
    j.remarks=inputLine("Remarks (or Enter): ");
    j.id=nextJob++;
    j.status="Received";
    jobs[j.id]=j; waitingJobs.push(j.id); recentChanges.push(j.id); persist();
    cout << "Job created. Job card ID: " << j.id << '\n';
}

void diagnosis() {
    if (waitingJobs.empty()) { cout << "No jobs are waiting for diagnosis.\n"; return; }
    Job &j=getJob(waitingJobs.front());
    cout << "Next job in queue:\n";
    printJob(j);
    string found=requiredInput("Diagnosis (text): ");
    double labour=readDouble("Labour cost (Rs): ");
    double estimate=readDouble("Parts estimate (Rs): ");
    string remarks=inputLine("Remarks (or Enter): ");
    j.diagnosis=found; j.labour=labour; j.estParts=estimate; j.remarks=remarks;
    j.status="Awaiting Approval";
    waitingJobs.pop();
    recentChanges.push(j.id);
    persist();
    cout<<"Diagnosis saved for Job #"<<j.id<<". Job is Awaiting Approval.\n";
}

void approveJob() {
    int id = readInt("Job ID (number): ",1);

    Job &j = getJob(id);

    if (j.status != "Awaiting Approval")
        throw runtime_error("Job is not waiting for approval (status: " + j.status + ")");

    cout << "\nJob Details:\n";
    printJob(j);

    int choice = readInt("Approve? (1=Yes, 0=No): ",0,1);

    if (choice == 1) {
        j.approved = true;
        j.status = "Diagnosed";
        recentChanges.push(j.id);

        persist();

        cout << "Customer approval recorded successfully. Status: Diagnosed\n";
    }
    else {
        cout << "Customer approval not given. Use option 23 to cancel the job.\n";
    }
}

void assignTechnician() {
    int id=readInt("Job ID (number): ",1);
    Job &j=getJob(id);
    if (!j.approved || j.status!="Diagnosed")
        throw runtime_error("Only an approved, Diagnosed job can be assigned (status: " + j.status + ")");
    cout<<"Available technicians:\n";
    int shown=0;
    for (auto &p:technicians)
        if (p.second.available && p.second.workload<MAX_WORKLOAD) {
            cout<<p.first<<" - "<<p.second.name << " (" << p.second.skill
                << "), workload " << p.second.workload << "/" << MAX_WORKLOAD << '\n';
            shown++;
        }
    if (!shown) throw runtime_error("No technician is available");
    int tid=readInt("Technician ID (number): ",1);
    auto it=technicians.find(tid);
    if (it==technicians.end()) throw runtime_error("Technician ID not found");
    if (!it->second.available) throw runtime_error("Technician is unavailable");
    if (it->second.workload>=MAX_WORKLOAD)
        throw runtime_error("Technician capacity exceeded");
    j.technicianId=tid;
    it->second.workload++;
    j.status="In Repair";
    recentChanges.push(j.id);
    persist();
    cout<<"Technician assigned and job moved to In Repair.\n";
}

void changeProgress() {
    int id=readInt("Job ID (number): ",1);
    Job &j=getJob(id);
    cout<< "Current status: " << j.status << "\n1. Testing\n2. Ready\n";
    int ch=readInt("Stage (1=Testing, 2=Ready): ",1,2);
    if (ch==1 && j.status=="In Repair") j.status="Testing";
    else if (ch==2 && j.status=="Testing") j.status="Ready";
    else throw runtime_error(string("Invalid status transition from ") + j.status
                             + " to " + (ch==1 ? "Testing" : "Ready"));
    recentChanges.push(j.id);
    persist();
    cout << "Job status updated to " << j.status << ".\n";
}

void usePart() {
    int jid=readInt("Job ID (number): ",1);
    Job &j=getJob(jid);
    if (j.status!="In Repair" && j.status!="Testing")
        throw runtime_error("Parts can be issued only during repair/testing");
    int pid=readInt("Part ID (number): ",1);
    auto it=parts.find(pid);
    if (it==parts.end()) throw runtime_error("Part ID not found");
    cout << "Available stock: " << it->second.quantity << '\n';
    int qty=readInt("Quantity used (number): ",1);
    if (qty>it->second.quantity) throw runtime_error("Insufficient stock");
    if (!readInt("Confirm? (1=Yes, 0=No): ",0,1)) {
        cout << "Not confirmed. Stock unchanged.\n";
        return;
    }
    it->second.quantity-=qty;
    j.partsCost = roundMoney(j.partsCost + qty*it->second.cost);
    usages.push_back(makeUsage(jid, pid, qty, it->second.cost, false));
    persist();
    cout << "Part usage confirmed. Remaining stock: " << it->second.quantity << '\n';
}

void makeInvoice() {
    int jid=readInt("Job ID (number): ",1);
    Job &j=getJob(jid);
    if (usedinvoiceJobs.count(jid)) throw runtime_error("Invoice already exists for this job");
    if (j.status!="Ready")
        throw runtime_error("Invoice can be generated only for a Ready job (status: " + j.status + ")");
    Invoice i;
    i.jobId=jid; i.labour=j.labour; i.parts=j.partsCost;
    i.extra=readDouble("Extra charges (Rs, or 0): ");
    i.id=nextInvoice++;
    invoices[i.id]=i; usedinvoiceJobs.insert(jid); persist();
    cout << "Labour: " << i.labour << " + Parts: " << i.parts
         << " + Additional: " << i.extra << '\n';
    cout << "Invoice generated: " << i << '\n';
}

void recordPayment() {
    int id=readInt("Invoice ID (number): ",1);
    auto it=invoices.find(id);
    if (it==invoices.end()) throw runtime_error("Invoice not found");
    Invoice &i=it->second;
    if (i.balance()<=0) throw runtime_error("Invoice is already fully paid");
    cout << i << '\n';
    double amount=readDouble("Payment (Rs): ",0.01);
    if (amount>i.balance()) throw runtime_error("Payment exceeds outstanding balance");
    i.paid=roundMoney(i.paid+amount); persist();
    cout << "Payment saved. Balance: " << i.balance() << '\n';
}

void deliverItem() {
    int id=readInt("Invoice ID (number): ",1);
    auto it=invoices.find(id);
    if (it==invoices.end()) throw runtime_error("Invoice not found");
    Invoice &i=it->second;
    if (i.delivered) throw runtime_error("Item is already delivered");
    if (i.balance()>0) throw runtime_error("Outstanding payment must be cleared");
    Job &j=getJob(i.jobId);
    if (j.status!="Ready") throw runtime_error("Job is not ready for delivery");
    i.acknowledgement=requiredInput("Received by (name): ");
    i.delivered=true;
    j.status="Delivered";
    releaseTechnician(j);
    completejobs.push_back(j.id);
    recentChanges.push(j.id);
    persist();
    cout << "Delivery recorded. Job status: Delivered\n";
}

void cancelJob() {
    int id=readInt("Job ID (number): ",1);
    Job &j=getJob(id);
    if (j.status=="Cancelled") throw runtime_error("Job is already cancelled");
    if (j.status=="Testing" || j.status=="Ready" || j.status=="Delivered")
        throw runtime_error("A job in " + j.status + " stage cannot be cancelled");
    if (!readInt("Cancel job? (1=Yes, 0=No): ",0,1)) {
        cout << "Job not cancelled.\n";
        return;
    }
    for (auto &u:usages) if (u.jobId==id && !u.reversed) {
        auto it=parts.find(u.partId);
        if (it!=parts.end()) {
            it->second.quantity+=u.quantity;
            cout << "Returned to stock: " << u.quantity << " x " << it->second.name
                 << " (stock now " << it->second.quantity << ")\n";
        }
        u.reversed=true;
    }
    if (j.status=="In Repair") {
        releaseTechnician(j);
        cout << "Technician workload reduced.\n";
    }
    j.status="Cancelled"; j.approved=false; j.partsCost=0;
    recentChanges.push(j.id);
    rebuildQueue();
    persist();
    cout << "Job #" << id << " cancelled.\n";
}

void setAvailability() {
    if (technicians.empty()) { cout << "No technicians.\n"; return; }
    for (auto &p:technicians)
        cout << p.first << " - " << p.second.name << " | "
             << (p.second.available ? "Available" : "Unavailable")
             << " | Workload " << p.second.workload << "/" << MAX_WORKLOAD << '\n';
    int id=readInt("Technician ID (number): ",1);
    auto it=technicians.find(id);
    if (it==technicians.end()) throw runtime_error("Technician ID not found");
    it->second.available=readInt("Available? (1=Yes, 0=No): ",0,1)==1;
    persist();
    cout << "Availability updated.\n";
}

void showQueue() const {
    if (waitingJobs.empty()) { cout << "No jobs are waiting for diagnosis.\n"; return; }
    queue<int> copy=waitingJobs;
    cout << "Waiting queue (first come, first served):\n";
    for (int pos=1; !copy.empty(); pos++, copy.pop()) {
        const Job &j=jobs.at(copy.front());
        cout << pos << ". Job #" << j.id << " | " << j.itemType
             << " | Received: " << j.intakeDate << '\n';
    }
}

static void printRow(const Job &j) {
    cout << "Job #" << j.id << " | " << j.itemType << " | Intake: " << j.intakeDate
         << " | Due: " << j.dueDate << " | " << j.priority << " | " << j.status << '\n';
}

void filterJobs() const {
    cout << "Filter by: 1. Status  2. Item type  3. Intake date  4. Priority\n";
    int ch=readInt("Choice (1-4): ",1,4);
    JobFilter filters[]={matchStatus, matchItem, matchDate, matchPriority};
    const char *hints[]={"Status (e.g. Received)", "Item (e.g. Laptop)",
                         "Intake date (DD-MM-YYYY)", "Priority (Low/Normal/High)"};
    string value=requiredInput(string(hints[ch-1]) + ": ");
    int found=0;
    for (auto &p:jobs) if (filters[ch-1](p.second, value)) { printRow(p.second); found++; }
    if (!found) cout << "No matching records found.\n";
    else cout << found << " matching record(s).\n";
}

void exceptionReport() const {
    cout << "\n----EXCEPTION REPORT----\n";
    int n=0;
    cout << "\nOverdue jobs:\n";
    for (auto &p:jobs) if (isOverdue(p.second)) { printRow(p.second); n++; }
    if (!n) cout << "None\n";
    n=0;
    cout << "\nJobs pending customer approval:\n";
    for (auto &p:jobs) if (p.second.status=="Awaiting Approval") { printRow(p.second); n++; }
    if (!n) cout << "None\n";
    n=0;
    cout << "\nInvoices with pending payment:\n";
    for (auto &p:invoices) if (p.second.balance()>0) { cout << p.second << '\n'; n++; }
    if (!n) cout << "None\n";
    n=0;
    cout << "\nLow stock parts:\n";
    for (auto &p:parts) if (p.second.quantity<=p.second.reorder) {
        cout << p.second.name << " | Qty: " << p.second.quantity
             << " | Reorder at: " << p.second.reorder << '\n'; n++;
    }
    if (!n) cout << "None\n";
}

void searchJob() const {
    int id=readInt("Job ID (number): ",1);
    auto it=jobs.find(id);
    if (it==jobs.end()) { cout << "Job not found.\n"; return; }
    printJob(it->second);
}

static void printJob(const Job &j) {
    cout << "\nJob #" << j.id << " | Customer #" << j.customerId
         << " | Item: " << j.itemType << " " << j.brand
         << " | Serial: " << j.serial << "\nIssue: " << j.issue
         << "\nAccessories: " << j.accessories << " | Condition: " << j.condition
         << "\nRemarks: " << j.remarks
         << "\nDiagnosis: " << j.diagnosis << "\nPriority: " << j.priority
         << " | Status: " << j.status << "\nIntake: " << j.intakeDate << " | Due: " << j.dueDate
         << " | Technician: " << j.technicianId
         << "\nLabour: " << j.labour << " | Estimated parts: " << j.estParts
         << " | Parts used: " << j.partsCost << '\n';
}

void listJobs() const {
    if (jobs.empty()) { cout << "No jobs available.\n"; return; }
    for (auto &p:jobs) printJob(p.second);
}

void updateCustomer() {
    int id=readInt("Customer ID (number): ",1);
    Customer &c=getCustomer(id);
    Customer updated=c;
    updated.name=requiredInput("New name (text): ");
    updated.phone=readPhone("New phone (10 digits): ");
    checkPhoneUnique(updated.phone, id);
    updated.address=requiredInput("New address (text): ");
    c=updated;
    persist(); cout << "Customer updated.\n";
}

void listCustomers() const {
    if (customers.empty()) { cout << "No customers.\n"; return; }
    for (auto &p:customers)
        cout << p.first << " | " << p.second.name << " | "
             << p.second.phone << " | " << p.second.address << '\n';
}

void listParts() const{
    if(parts.empty()) { cout << "No parts.\n"; return; }
    for(auto &p:parts){
        const Part &x=p.second;
        cout<<x.id<<" | "<<x.name<< "| Qty: "<<x.quantity
            <<" | Reorder at: "<<x.reorder<<" | Cost: "<<x.cost;
        if(x.quantity<=x.reorder)cout<<" ** LOW STOCK **";
        cout<<'\n';
    }
}

void reports() const {
    cout << "\n----REPORTS----\n";
    cout << "\n[Customers]\nTotal Customers: "<<customers.size() << '\n';

    cout << "\n[Jobs]\nTotal jobs: "<<jobs.size() << '\n';
    int open=0, delayed=0;
    map<string,int> statusCount;
    for(auto &p:jobs){
        const Job &j=p.second;
        if (isOpen(j)) open++;
        if (isOverdue(j)) delayed++;
        statusCount[j.status]++;
    }
    if (jobs.empty()) cout << "No job records found.\n";
    else {
        cout <<"Open jobs: "<<open<<"\nDelayed jobs: "<<delayed<<'\n';
        for(auto &p:statusCount)cout<<p.first<<": "<<p.second<<'\n';
    }

    cout<<"\n[Technician workload]\n";
    if (technicians.empty()) cout << "No technician records found.\n";
    for(auto &p:technicians)
        cout<<p.first<<" "<<p.second.name<<": "<<p.second.workload<<'\n';

    cout<<"\n[Inventory]\n";
    if (parts.empty()) cout << "No part records found.\n";
    else {
        long long units=0; double value=0;
        for (auto &p:parts) { units+=p.second.quantity; value+=p.second.quantity*p.second.cost; }
        cout << "Part types: " << parts.size() << " | Units in stock: " << units
             << " | Stock value: " << value << '\n';
    }
    cout<<"Low stock parts:\n";
    bool found=false;
    for (auto &p:parts) if (p.second.quantity<=p.second.reorder){
        found=true; cout<<p.second.name<<"("<<p.second.quantity<<")\n";
    }
    if (!found) cout<<"None\n";

    cout<<"\n[Parts usage]\n";
    map<int,int> usedQty; double usedValue=0;
    for (auto &u:usages) if (!u.reversed) {
        usedQty[u.partId]+=u.quantity; usedValue+=u.quantity*u.unitCost;
    }
    if (usedQty.empty()) cout << "No parts have been used.\n";
    else {
        for (auto &p:usedQty) {
            auto it=parts.find(p.first);
            cout << (it==parts.end() ? "Unknown part" : it->second.name)
                 << ": " << p.second << " unit(s)\n";
        }
        cout << "Total value of parts used: " << usedValue << '\n';
    }

    cout<<"\n[Billing]\n";
    if (invoices.empty()) cout << "No invoice records found.\n";
    double billed=0, revenue=0, due=0;
    for(auto &p:invoices) {
        billed+=p.second.total(); revenue+=p.second.paid; due+=p.second.balance();
    }
    cout<<"Invoices: "<<invoices.size()<<" | Total billed: "<<billed
        <<"\nRevenue received: "<<revenue<<" | Outstanding: " << due << '\n';
}

int countCustomerJobs(map<int,Job>::const_iterator it,int customerId) const{
    if(it==jobs.end()) return 0;
    int here=(it->second.customerId==customerId)?1:0;
    auto next=it; ++next;
    return here+countCustomerJobs(next,customerId);
}

void customerHistory() const{
    int id=readInt("Customer ID (number): ",1);
    if(!customers.count(id)) throw runtime_error("Customer not found");
    cout<<"Service history for " <<customers.at(id).name<<":\n";
    int count=0;
    for(auto &p:jobs)if(p.second.customerId==id){
        printJob(p.second); count++;
    }
    cout<<"Total jobs (recursive count): " <<countCustomerJobs(jobs.begin(),id)<<'\n';
    if(!count)cout<<"No service history.\n";
}

void sortJobs() const {
    if (jobs.empty()) { cout << "No jobs available.\n"; return; }
    cout << "Sort by: 1. Due date  2. Job ID  3. Priority  4. Status\n";
    int ch=readInt("Choice (1-4): ",1,4);
    vector<Job> v;
    for(auto &p:jobs) v.push_back(p.second);
    stable_sort(v.begin(),v.end(),[ch](const Job&a,const Job&b){
        if (ch==1) return dateKey(a.dueDate)<dateKey(b.dueDate);
        if (ch==3) return priorityRank(a.priority)<priorityRank(b.priority);
        if (ch==4) return a.status<b.status;
        return a.id<b.id;
    });
    cout << "Sorted jobs:\n";
    for (auto &j:v) printRow(j);
}

void binaryDemo() const {
    struct Sample { int id; int jobId; double total; double paid; };
    vector<Sample> original;
    for (auto &p:invoices)
        original.push_back({p.first, p.second.jobId, p.second.total(), p.second.paid});
    if (original.empty()) {
        cout << "No invoices yet, so a sample record is used.\n";
        original.push_back({1, 1, 125.50, 100.00});
    }
    {
        ofstream out(BINARY_FILE,ios::binary);
        if (!out) throw runtime_error("Cannot open binary file for writing");
        for (auto &s:original)
            out.write(reinterpret_cast<const char*>(&s),sizeof(s));
        if (!out) throw runtime_error("Binary write failed");
    }
    ifstream in(BINARY_FILE,ios::binary);
    if (!in) throw runtime_error("Cannot open binary file for reading");
    for (auto &s:original) {
        Sample r{};
        in.read(reinterpret_cast<char*>(&r),sizeof(r));
        if (!in) throw runtime_error("Binary read failed");
        cout << "Saved:    ID " << s.id << ", Job " << s.jobId << ", total " << s.total
             << ", paid " << s.paid << '\n';
        cout << "Restored: ID " << r.id << ", Job " << r.jobId << ", total " << r.total
             << ", paid " << r.paid << '\n';
        if (r.id!=s.id || r.jobId!=s.jobId || r.total!=s.total || r.paid!=s.paid)
            throw runtime_error("Restored fields do not match");
    }
    cout << "All restored fields match the saved values.\n";
}

void saveAndRestart() {
    writeFiles();
    cout << "Data saved to files.\n";
    customers.clear(); technicians.clear(); parts.clear(); jobs.clear();
    invoices.clear(); usages.clear(); usedinvoiceJobs.clear(); completejobs.clear();
    waitingJobs = queue<int>();
    recentChanges = stack<int>();
    nextCustomer = nexttech = nextPart = nextJob = nextInvoice = 1;
    cout << "Memory cleared. Restarting...\n";
    readFiles();
    cout << "Restored -> Customers: " << customers.size()
         << ", Technicians: " << technicians.size() << ", Parts: " << parts.size()
         << ", Jobs: " << jobs.size() << ", Invoices: " << invoices.size() << '\n';
}

static int countLines(const string &name) {
    ifstream f(name);
    if (!f) throw runtime_error("Cannot open " + name + ": file is missing");
    string line;
    int lines=0;
    while (getline(f, line)) lines++;
    return lines;
}

void checkDataFile() const {
    string name=requiredInput("File name (e.g. parts.txt): ");
    try {
        int lines=countLines(name);
        cout << name << " loaded. Lines: " << lines << '\n';
    } catch (const runtime_error &) {
        cout << "File error while loading " << name << ". Existing records are safe.\n";
        throw;
    }
}

void partsAnalysis() const {
    if (parts.empty()) { cout << "No parts.\n"; return; }
    vector<Part> v;
    for (auto &p:parts) v.push_back(p.second);
    sort(v.begin(), v.end(), [](const Part &a, const Part &b){ return a.quantity<b.quantity; });
    cout << "Parts sorted by quantity:\n";
    for (auto &p:v) showRecord(p);

    auto top=max_element(v.begin(), v.end(), [](const Part &a, const Part &b){
        return a.quantity*a.cost < b.quantity*b.cost; });
    cout << "Highest stock value: " << top->name << '\n';

    int n=static_cast<int>(v.size());
    int *stock=new int[n];
    for (int i=0;i<n;i++) *(stock+i)=v[i].quantity;
    long long units=0;
    for (int *p=stock; p<stock+n; ++p) units+=*p;
    delete[] stock;

    double value=0;
    for (auto &p:v) value+=p.quantity*p.cost;
    printValue("Total units", units);
    printValue("Total stock value", value);
}

void jobAnalysis() const {
    ReportService report;
    const Service *service=&report;
    cout << "---- " << service->category() << " ----\n";
    if (jobs.empty()) { cout << "No jobs available.\n"; return; }

    const string priorities[PRIORITY_COUNT]={"High","Normal","Low"};
    const string statuses[STATUS_COUNT]={"Received","Awaiting Approval","Diagnosed",
        "In Repair","Testing","Ready","Delivered","Cancelled"};
    int table[PRIORITY_COUNT][STATUS_COUNT]={};
    vector<string> allStatus;
    for (auto &p:jobs) {
        int row=priorityRank(p.second.priority)-1;
        for (int col=0;col<STATUS_COUNT;col++)
            if (p.second.status==statuses[col]) table[row][col]++;
        allStatus.push_back(p.second.status);
    }
    cout << "Jobs by priority and status:\n";
    for (int row=0;row<PRIORITY_COUNT;row++)
        for (int col=0;col<STATUS_COUNT;col++)
            if (table[row][col])
                cout << priorities[row] << " | " << statuses[col] << " : " << table[row][col] << '\n';

    printValue("Delivered jobs", count(allStatus.begin(), allStatus.end(), string("Delivered")));

    RecordBox<int> delivered;
    for (int id:completejobs) delivered.add(id);
    printValue("Completed job list size", delivered.size());
    cout << "Delivered job IDs:\n";
    showVector(vector<int>(completejobs.begin(), completejobs.end()));

    cout << "Recent status changes (latest first):\n";
    stack<int> copy=recentChanges;
    if (copy.empty()) cout << "None\n";
    for (int i=0; i<5 && !copy.empty(); i++, copy.pop()) cout << "Job #" << copy.top() << '\n';

    RevenueAccount all;
    RevenueAccount handedOver(0.0, 0.0);
    for (auto &p:invoices) {
        all.add(p.second);
        if (p.second.delivered) handedOver.add(p.second);
    }
    RevenueAccount snapshot(all);
    cout << "[All invoices]\n";
    printRevenue(snapshot);
    cout << "[Delivered items]\n";
    printRevenue(handedOver);
    printValue("Revenue accounts created", RevenueAccount::accountsCreated());
}

void searchByName() const {
    string wanted=lower(requiredInput("Name to search (text): "));
    int found=0;
    for (auto &p:customers) if (lower(p.second.name)==wanted) { showRecord(p.second); found++; }
    for (auto &p:technicians) if (lower(p.second.name)==wanted) { showRecord(p.second); found++; }
    vector<string> names;
    vector<Part> items;
    for (auto &p:parts) { names.push_back(lower(p.second.name)); items.push_back(p.second); }
    auto it=find(names.begin(), names.end(), wanted);
    if (it!=names.end()) { showRecord(items[it-names.begin()]); found++; }
    if (!found) cout << "No record found with that name.\n";
}

void menu() const {
    if (TEST_MODE) return;
    cout
         << "\n"
         << "====================================================\n"
         << "               REPAIR SERVICE SYSTEM\n"
         << "====================================================\n"
         << " RECORDS\n"
         << "   1. Register customer          2. Add technician\n"
         << "   3. Add spare part            15. Update customer\n"
         << "  16. List customers            17. List parts\n"
         << "  27. Technician availability\n"
         << "\n"
         << " REPAIR WORK\n"
         << "   4. Create repair job          5. Diagnose job\n"
         << "   6. Customer approval          7. Assign technician\n"
         << "   8. Update progress            9. Use parts\n"
         << "  23. Cancel job\n"
         << "\n"
         << " BILLING\n"
         << "  10. Generate invoice          11. Record payment\n"
         << "  12. Deliver item\n"
         << "\n"
         << " SEARCH AND REPORTS\n"
         << "  13. Search job                14. List all jobs\n"
         << "  18. Summary report            19. Customer history\n"
         << "  20. Sort jobs                 24. Filter jobs\n"
         << "  25. Waiting queue             26. Exception report\n"
         << "  30. Parts analysis            31. Job analysis\n"
         << "  32. Search by name\n"
         << "\n"
         << " FILES\n"
         << "  21. Binary file demo          22. Save all data\n"
         << "  28. Save and restart          29. Load data file\n"
         << "----------------------------------------------------\n"
         << "   0. Exit\n";
}

public:
    RepairSystem() { loadAll(); }
    ~RepairSystem() { try { saveAll(); } catch (...) {} }

void run() {
    RepairService repair;
    Service *service=&repair;
    if (!TEST_MODE) cout << service->category() << " management started.\n";
    try {
    while (true) {
        menu();
        string text=inputLine("\nMenu choice (0-32): ");
        int choice=-1;
        if (!text.empty() && text.size()<=2 && text.find_first_not_of("0123456789")==string::npos)
            choice=stoi(text);
        try {
            switch(choice) {
                case 1:
                    registerCustomer();
                    break;
                case 2:
                    addTechnician();
                    break;
                case 3:
                    addPart();
                    break;
                case 4:
                    createJob();
                    break;
                case 5:
                    diagnosis();
                    break;
                case 6:
                    approveJob();
                    break;
                case 7:
                    assignTechnician();
                    break;
                case 8:
                    changeProgress();
                    break;
                case 9:
                    usePart();
                    break;
                case 10:
                    makeInvoice();
                    break;
                case 11:
                    recordPayment();
                    break;
                case 12:
                    deliverItem();
                    break;
                case 13:
                    searchJob();
                    break;
                case 14:
                    listJobs();
                    break;
                case 15:
                    updateCustomer();
                    break;
                case 16:
                    listCustomers();
                    break;
                case 17:
                    listParts();
                    break;
                case 18:
                    reports();
                    break;
                case 19:
                    customerHistory();
                    break;
                case 20:
                    sortJobs();
                    break;
                case 21:
                    binaryDemo();
                    break;
                case 22:
                    saveAll();
                    cout << "All records saved.\n";
                    break;
                case 23:
                    cancelJob();
                    break;
                case 24:
                    filterJobs();
                    break;
                case 25:
                    showQueue();
                    break;
                case 26:
                    exceptionReport();
                    break;
                case 27:
                    setAvailability();
                    break;
                case 28:
                    saveAndRestart();
                    break;
                case 29:
                    checkDataFile();
                    break;
                case 30:
                    partsAnalysis();
                    break;
                case 31:
                    jobAnalysis();
                    break;
                case 32:
                    searchByName();
                    break;
                case 0:
                    saveAll();
                    if (!TEST_MODE) cout << "Data saved. Goodbye!\n";
                    return;
                default:
                    cout << "Invalid menu option. Please choose from 0 to 32.\n";
            }
        } catch (const exception &e) {
            cout << "Operation failed: " << e.what() << '\n';
        }
        if (!TEST_MODE) inputLine("\nPress Enter to continue...");
    }
    } catch (const InputClosed &) {
        persist();
        cout << "\nInput closed. Data saved.\n";
    }
}
};

int main() {
    cout << fixed << setprecision(2);
    try {
        RepairSystem system;
        system.run();
    } catch (const exception &e) {
        cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}