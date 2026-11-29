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
using namespace std;

const string CUSTOMER_FILE = "customers.txt";
const string TECH_FILE = "technicians.txt";
const string PART_FILE = "parts.txt";
const string INVOICE_FILE = "Invoices.txt";

string clean(string s){
    for(char &c : s) if (c == '|') c = '/';
    return s;
}

string inputLine(const string &message){
    cout<<message;
    string s;
    getline(cin, s);
    return clean(s);
}

int readInt(const string &message, int low=0, int high = 1000000000){
    while(true){
        cout<<message;
        string s;
        getline(cin, s);
        try {
            size_t p;
            int n=stoi(s, &p);
            if(p!=s.size() || n<low || n>high)
                throw invalid_argument("range");
            return n;
        } catch (...){
            cout<<"Invalid number. try again. \n";
        }
    }
}

double readDouble(const string &message, double low=0){
    while(true){
        cout<<message;
        string s;
        getline(cin, s);
        try{
            size_t p;
            double n=stod(s, &p);
            if(p!=s.size() || n<low)
                throw invalid_argument("range");
            return n;
        } catch(...){
            cout<<"Enter a valid non-negative amount.\n";
        }
    }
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
    double labour=0, partsCost=0;
    bool approved=false;
};

struct Invoice{
    int id{}, jobId{};
    double labour=0, parts=0, extra=0, paid=0;
    bool delivered=false;
    string acknowledgement;
    double total() const { return labour + parts + extra; }
    double balance() const{ return total() - paid; }
    bool operator<(const Invoice &other) const { return id < other.id; }
};

ostream& operator<<(ostream &out, const Invoice &i) {
    out<<"Invoice #" << i.id << " | Job #" << i.jobId
       <<" | Total: " << fixed << setprecision(2) << i.total()
       <<" | Paid: " << i.paid << " | Balance: " << i.balance();
    return out;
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
    string category() const override { return "report service"; } 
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
    int nextCustomer = 1, nexttech = 1, nextPart = 1, nextJob = 1, nextInvoice=1;
    
static vector<string> split(const string &s) {
    vector<string> v;
    string part;
    stringstream ss(s);
    while (getline(ss, part, '|')) v.push_back(part);
    return v;
}

void saveCustomers() const{
    ofstream f(CUSTOMER_FILE);
    if (!f) throw runtime_error("Cannot write customers file");
    for (auto &p : customers){
        f << p.second.id << '|' << p.second.name << '|' << p.second.phone << '\n';
    }
}

void saveTechnicains() const {
    ofstream f(TECH_FILE);
    if (!f) throw runtime_error("Cannot write technicians file");
    for (auto &p : technicians){
        f << p.second.id << '|'
          << p.second.name << '|'
          << p.second.skill << '|'
          << p.second.available << '|'
          << p.second.workload << '\n';
    }
}

void saveParts() const {
    ofstream f(PART_FILE);
    if (!f) throw runtime_error("Cannot write parts file");
    for (auto &p : parts){
        f << p.second.id << '|' <<p.second.name << '|' << p.second.quantity
          << '|' << p.second.reorder << '|' <<p.second.cost << '\n';
    }
}

void saveJobs() const {
    ofstream f("jobs.txt");
    if (!f) throw runtime_error("Cannot write jobs file");
    for (auto &p : jobs) {
        const Job &j = p.second;
        f << j.id << '|' << j.customerId << '|' << j.technicianId << '|'
          << j.itemType << '|' << j.brand << '|' << j.serial << '|' << j.issue
          << '|' << j.accessories << '|' << j.condition << '|' << j.intakeDate
          << '|' << j.dueDate << '|' << j.diagnosis << '|' << j.labour << '|'
          << j.priority << '|' << j.status << '|' << j.labour << '|'
          << j.partsCost << '|' << j.approved << '\n';
    }
}

void saveInvoices() const {
    ofstream f(INVOICE_FILE);
    if (!f) throw runtime_error("Cannot write invoice file");
    for (auto &p : invoices) {
        const Invoice &i = p.second;
        f << i.id << '|' << i.jobId << '|' << i.labour << '|' << i.parts
          << '|' << i.extra << '|' << i.paid << '|' <<i.delivered
          << '|' << i.acknowledgement << '\n';   
    }
}

void saveAll() const {
    saveCustomers(); saveTechnicains(); saveParts(); saveJobs(); saveInvoices();
}

void loadAll(){
    string line;
    ifstream f1(CUSTOMER_FILE);
    while (getline(f1, line)){
        auto v = split(line); if (v.size() < 4) continue;
        Customer c{stoi(v[0]), v[1], v[2], v[3]};
        customers[c.id]=c; nextCustomer=max(nextCustomer, c.id + 1);
    }
    ifstream f2(TECH_FILE);
    while (getline(f2, line)) {
        auto v = split(line); if (v.size() < 5) continue;
        Technician t{stoi(v[0]), v[1], v[2], stoi(v[3]) != 0, stoi(v[4])};
        technicians[t.id] = t; nexttech = max(nexttech, t.id + 1);
    }
    ifstream f3(PART_FILE);
    while (getline(f3, line)) {
        auto v = split(line); if (v.size() < 5) continue;
        Part p{stoi(v[0]), v[1], stoi(v[2]), stoi(v[3]), stod(v[4])};
        parts[p.id] = p; nextPart = max(nextPart, p.id + 1);
    }
    ifstream f4("jobs.txt");
    while (getline(f4, line)) {
        auto v = split(line); if (v.size() < 18) continue;
        Job j;
        j.id=stoi(v[0]); j.customerId=stoi(v[1]); j.technicianId=stoi(v[2]);
        j.itemType=v[3]; j.brand=v[4]; j.serial=v[5]; j.issue=v[6];
        j.accessories=v[7]; j.condition=v[8]; j.intakeDate=v[9]; j.dueDate=v[10];
        j.diagnosis=v[11]; j.remarks=v[12]; j.priority=v[13]; j.status=v[14];
        j.labour=stod(v[15]); j.partsCost=stod(v[16]); j.approved=stoi(v[17]) != 0;
        jobs[j.id]=j; nextJob=max(nextJob,j.id+1);
        if (j.status == "Received" || j.status == "Awaiting Approval") waitingJobs.push(j.id);
        if (j.status == "Delivered") completejobs.push_back(j.id);
    }
    ifstream f5(INVOICE_FILE);
    while (getline(f5, line)) {
        auto v = split(line); if (v.size() < 8) continue;
        Invoice i;
        i.id=stoi(v[0]); i.jobId=stoi(v[1]); i.labour=stod(v[2]);
        i.parts=stod(v[3]); i.extra=stod(v[4]); i.paid=stod(v[5]);
        i.delivered=stoi(v[6]) != 0; i.acknowledgement=v[7];
        invoices[i.id]=i; usedinvoiceJobs.insert(i.jobId);
        nextInvoice=max(nextInvoice,i.id+1);
    }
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
    if (it==jobs.end()) throw runtime_error("Jon ID not found");
    return it->second;
}

void registerCustomer(){
    Customer c;
    c.id=nextCustomer++;
    c.name=inputLine("Customer name: ");
    c.phone=inputLine("Phone number: ");
    c.address=inputLine("Address: ");
    if (c.name.empty() || c.phone.empty()) throw runtime_error("Name and phone are mandatory");
    for (auto &x:customers) if (x.second.phone==c.phone)
         throw runtime_error("Phone number already registered");
    customers[c.id]=c; persist();
    cout<<"Customer registered. Customer ID: "<<c.id<<'\n';
}

void addTechnician(){
    Technician t;
    t.id=nexttech++;
    t.name=inputLine("Technician name: ");
    t.skill=inputLine("Skill/speciality: ");
    if (t.name.empty() || t.skill.empty()) throw runtime_error("Required field is blank");
    technicians[t.id]=t; persist();
    cout<<"Technician added. ID: "<<t.id<< '\n';
}

void addPart() {
    Part p;
    p.id=nextPart++;
    p.name=inputLine("Part name: ");
    p.quantity=readInt("Initial quantity: ");
    p.reorder=readInt("reorder level: ");
    p.cost=readDouble("Unit cost: ");
    if (p.name.empty()) throw runtime_error("Part name is mandatory");
    parts[p.id]=p; persist();
    cout<<"Part added. ID: "<<p.id << '\n';
}

void createJob() {
    Job j;
    j.id=nextJob++;
    j.customerId=readInt("Customer ID: ",1);
    getCustomer(j.customerId);
    j.itemType=inputLine("Item type: ");
    j.brand=inputLine("Brand/model: ");
    j.serial=inputLine("Serial number: ");
    j.issue=inputLine("Reported issue: ");
    j.accessories=inputLine("Accessories received: ");
    j.condition=inputLine("Initial condition: ");
    j.intakeDate=inputLine("Intake date (DD-MM-YYYY): ");
    j.dueDate=inputLine("Estimated completion date: ");
    j.priority=inputLine("Priority (Low/Normal/High): ");
    j.remarks=inputLine("Preliminary inspection remarks: ");
    if (j.itemType.empty() || j.serial.empty() || j.issue.empty())
        throw runtime_error("Item type, serial number and issue are mandatory");
    for (auto &x:jobs) if (x.second.serial==j.serial)
        throw runtime_error("An active record already uses this serial number");
    j.status="Received";
    jobs[j.id]=j; waitingJobs.push(j.id); persist();
    cout << "Job created. Job card ID: " << j.id << '\n';
}

void diagnosis() {
    int id=readInt("Job ID: ",1);
    Job &j=getJob(id);
    if (j.status!="Received") throw runtime_error("Only Received jobs can be diagnosed");
    j.diagnosis=inputLine("Diagnosis: ");
    j.labour=readDouble("Estimated labour cost: ");
    j.partsCost=readDouble("Estimated parts cost: ");
    j.remarks=inputLine("Inspection remarks: ");
    j.status="Awaiting Approval";
    persist();
    cout<<"Diagnosis saved. Job is Awaiting Approval.\n";
}

void approveJob() {
    int id = readInt("Job ID: ",1);

    Job &j = getJob(id);

    if (j.status != "Awaiting Approval")
        throw runtime_error("Job is not waiting for approval");

    cout << "\nJob Details:\n";
    printJob(j);

    int choice = readInt("Customer approval (1-Yes, 0-No): ",0,1);

    if (choice == 1) {
        j.approved = true;
        j.status = "Diagnosed";

        persist();

        cout << "Customer approval recorded successfully.\n";
    }
    else {
        cout << "Customer approval not given.\n";
    }
}

void assignTechnician() {
    int id=readInt("Job ID: ",1);
    Job &j=getJob(id);
    if (!j.approved || (j.status!="Diagnosed" && j.status!="Received"))
        throw runtime_error("Job must be approved before assignment");
    cout<<"Available technicians:\n";
    for (auto &p:technicians)
        if (p.second.available) cout<<p.first<<" - "<<p.second.name  
              << " (" << p.second.skill << "), workload" << p.second.workload << '\n';
    int tid=readInt("Techinician ID: ",1);
    auto it=technicians.find(tid);
    if (it==technicians.end() || !it->second.available)
        throw runtime_error("Technicians not found or unavailable");
    j.technicianId=tid;
    it->second.workload++;
    j.status="In Repair";
    persist();
    cout<<"Technician assigned and job moved to In Repair.\n";
}

void changeProgress() {
    int id=readInt("Job ID: ",1);
    Job &j=getJob(id);
    cout<< "1. Testing\n2. Ready\n3. Delivered\n";
    int ch=readInt("New stage: ",1,3);
    if (ch==1 && j.status=="In Repair") j.status="Testing";
    else if (ch==2 && j.status=="Testing") j.status="Ready";
    else if (ch==3 && j.status=="Ready") {
        j.status="Delivered";
        if (j.technicianId && technicians.count(j.technicianId) &&
            technicians[j.technicianId].workload>0)
            technicians[j.technicianId].workload--;
        completejobs.push_back(j.id);
    } else throw runtime_error("Invalid status transition");
    persist();
    cout << "Job status updated to " << j.status << ".\n";
}

void usePart() {
    int jid=readInt("Job ID: ",1);
    Job &j=getJob(jid);
    if (j.status!="In Repair" && j.status!="Testing")
        throw runtime_error("Parts can be issued only during repair/testing");
    int pid=readInt("Part ID: ",1);
    auto it=parts.find(pid);
    if (it==parts.end()) throw runtime_error("Part ID not found");
    int qty=readInt("Quantity used: ",1);
    if (qty>it->second.quantity) throw runtime_error("Insufficient stock");
    it->second.quantity-=qty;
    j.partsCost += qty*it->second.cost;
    persist();
    cout << "Part usage confirmed. Remaining stock: " << it->second.quantity << '\n';
    }

void makeInvoice() {
    int jid=readInt("Job ID: ",1);
    Job &j=getJob(jid);
    if (j.status!="Ready" && j.status!="Delivered")
        throw runtime_error("Invoice can be generated only for a Ready/Delivered job");
    if (usedinvoiceJobs.count(jid)) throw runtime_error("Invoice already exists for this job");
    Invoice i;
    i.id=nextInvoice++; i.jobId=jid; i.labour=j.labour; i.parts=j.partsCost;
    i.extra=readDouble("Additional charges: ");
    invoices[i.id]=i; usedinvoiceJobs.insert(jid); persist();
    cout << "Invoice generated: " << i << '\n';
}
 
void recordPayment() {
    int id=readInt("Invoice ID: ",1);
    auto it=invoices.find(id);
    if (it==invoices.end()) throw runtime_error("Invoice not found");
        Invoice &i=it->second;
    if (i.balance()<=0) throw runtime_error("Invoice is already fully paid");
        double amount=readDouble("Payment amount: ",0.01);
    if (amount>i.balance()) throw runtime_error("Payment exceeds outstanding balance");
        i.paid+=amount; persist();
        cout << "Payment saved. Balance: " << i.balance() << '\n';
}

void deliverItem() {
    int id=readInt("Invoice ID: ",1);
    auto it=invoices.find(id);        
    if (it==invoices.end()) throw runtime_error("Invoice not found");
    Invoice &i=it->second;
    if (i.balance()>0) throw runtime_error("Outstanding payment must be cleared");
    Job &j=getJob(i.jobId);
    if (j.status!="Ready" && j.status!="Delivered")
        throw runtime_error("Job is not ready for delivery");
    i.acknowledgement=inputLine("Customer delivery acknowledgement: ");
    if (i.acknowledgement.empty()) throw runtime_error("Acknowledgement is mandatory");
    i.delivered=true;
    if (j.status=="Ready") {
        j.status="Delivered";
        if (j.technicianId && technicians.count(j.technicianId) &&
            technicians[j.technicianId].workload>0)
            technicians[j.technicianId].workload--;
    }
    persist();
    cout << "Delivery recorded.\n";
}

void searchJob() const {
    int id=readInt("Job ID: ",1);
    auto it=jobs.find(id);
    if (it==jobs.end()) { cout << "Job not found.\n"; return; }
    printJob(it->second);
}

static void printJob(const Job &j) {
    cout << "\nJob #" << j.id << " | Customer #" << j.customerId
         << " | Item: " << j.itemType << " " << j.brand
         << " | Serial: " << j.serial << "\nIssue: " << j.issue
         << "\nDiagnosis: " << j.diagnosis << "\nPriority: " << j.priority
         << " | Status: " << j.status << "\nDue: " << j.dueDate
         << " | Technician: " << j.technicianId
         << "\nLabour: " << j.labour << " | Parts: " << j.partsCost << '\n';
}

void listJobs() const {
    if (jobs.empty()) { cout << "No jobs available.\n"; return; }
    for (auto &p:jobs) printJob(p.second);
}

void updateCustomer() {
    int id=readInt("Customer ID: ",1);
    Customer &c=getCustomer(id);
    c.name=inputLine("New name: ");
    c.phone=inputLine("New phone: ");
    c.address=inputLine("New address: ");
    if (c.name.empty() || c.phone.empty()) throw runtime_error("Mandatory field cannot be blank");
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
    cout << "Total Customers: "<<customers.size() << '\n';
    cout << "Total jobs: "<<jobs.size() << '\n';
    int open=0, delayed=0;
    map<string,int> statusCount;
    for(auto &p:jobs){
        const Job &j=p.second;
        if (j.status!="Delivered" && j.status!="Cancelled") open++;
        if (j.status!="Delivered" && j.status!="Cancelled" && !j.dueDate.empty() && j.dueDate < "01-01-2000") delayed++;
        statusCount[j.status]++;
    }
    cout <<"Open jobs: "<<open<<"\nDelayed jobs (check due dates): "<<delayed<<'\n';
    for(auto &p:statusCount)cout<<p.first<<": "<<p.second<<'\n';
    cout<<"\nTechnician workload:\n";
    for(auto &p:technicians)
        cout<<p.first<<" "<<p.second.name<<": "<<p.second.workload<<'\n';
    cout<<"\nLow stock parts:\n";
    bool found=false;
    for (auto &p:parts) if (p.second.quantity<=p.second.reorder){
        found=true; cout<<p.second.name<<"("<<p.second.quantity<<")\n";
    }
    if (!found) cout<<"None\n";
    double revenue=0, due=0;
    for(auto &p:invoices) {revenue+=p.second.paid; due+=p.second.balance();}
    cout<<fixed<<setprecision(2)<<"Revenue received: "<<revenue
        <<" | Outstanding: " << due << '\n';
}

int countCustomerJobs(map<int,Job>::const_iterator it,int customerId) const{
    if(it==jobs.end()) return 0;
    int here=(it->second.customerId==customerId)?1:0;
    auto next=it; ++next;
    return here+countCustomerJobs(next,customerId);
}

void customerHistory() const{
    int id=readInt("Customerr ID: ",1);
    if(!customers.count(id)) throw runtime_error("Customer not found");
    cout<<"Service history for" <<customers.at(id).name<<":\n";
    int count=0;
    for(auto &p:jobs)if(p.second.customerId==id){
        printJob(p.second); count++;
    }
    cout<<"Total jobs (recursive count): " <<countCustomerJobs(jobs.begin(),id)<<'\n';
    if(!count)cout<<"No service history.\n";
}

void sortJobs() const {
    vector<Job> v;
    for(auto &p:jobs) v.push_back(p.second);
    sort(v.begin(),v.end(),[](const Job&a,const Job&b){return a.dueDate<b.dueDate;});
    cout << "Jobs sorted by due date:\n";
    for (auto &j:v) cout << j.id << " | " << j.dueDate << " | " << j.status << '\n';
}

void binaryDemo() const {
    struct Sample { int id; double amount; };
    Sample s{nextInvoice, 125.50}, restored{};
    {
        ofstream out("sample_binary.dat",ios::binary);
        if (!out) throw runtime_error("Cannot open binary file for writing");
        out.write(reinterpret_cast<const char*>(&s),sizeof(s));
    }
    {
        ifstream in("sample_binary.dat",ios::binary);
        if (!in) throw runtime_error("Cannot open binary file for reading");
        in.read(reinterpret_cast<char*>(&restored),sizeof(restored));
        if (!in) throw runtime_error("Binary read failed");
    }
    cout << "Binary record restored: ID " << restored.id
         << ", amount " << restored.amount << '\n';
}

void menu() const {
    cout << "\n========== REPAIR SERVICE SYSTEM ==========\n"
         << "1. Register customer       2. Add technician\n"
         << "3. Add spare part          4. Create repair job\n"
         << "5. Diagnose job            6. Record customer approval\n"
         << "7. Assign technician       8. Update job progress\n"
         << "9. Record parts usage     10. Generate invoice\n"
         << "11. Record payment        12. Deliver item\n"
         << "13. Search job            14. List all jobs\n"
         << "15. Update customer       16. List customers\n"
         << "17. Parts/low stock       18. Reports\n"
         << "19. Customer history      20. Sort jobs by due date\n"
         << "21. Binary file demo      22. Save all data\n"
         << "0. Exit\n";
}

public:
    RepairSystem() { loadAll(); }
    ~RepairSystem() { try { saveAll(); } catch (...) {} }

void run() {
    RepairService repair;
    Service *service=&repair;
    cout << service->category() << " management started.\n";
    while (true) {
        menu();
        int choice=readInt("Enter choice: ",0,22);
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
                case 0:
                    saveAll();
                    cout << "Data saved. Goodbye!\n";
                    return;
                default:
                    cout << "Invalid menu option.\n";
            }
        } catch (const exception &e) {
            cout << "Operation failed: " << e.what() << '\n';
        }
    }
}
};

int main() {
    try {
        RepairSystem system;
        system.run();
    } catch (const exception &e) {
        cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}

