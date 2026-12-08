#include <iostream>     // Used
#include <string>       // Used
#include <fstream>      // Used
#include <sstream>      // Used
#include <cstdlib>      // Used
#include <cctype>       // Used
#include <ctime>        // Used
#include <cstdio>       // Used
#include <iomanip>      // Used
#include <stdexcept>    // Used

//Custom Header Files
#include "utils.h"      // Used
using namespace std;

// Forward Class Declarations
class Account;
class User;
class Order;
class Trade;
class TradeLog;
class OrderQueue;
class OrderHeap;
class HashTable;
class MatchingEngine;
class OrderManager;
class FileHandler;
class StockExchange;

// OrderType Enumeration
enum class OrderType{ BUY, SELL };

// Account Module
class Account{
    private:
    double balance;
    public:
    Account(double initializationAmount = 0.0): balance(initializationAmount) {}
    double getBal(){ return balance; }
    void deposit(double amount){ 
        if(amount <= 0){
            throw runtime_error("Deposit Amount Must be Positive!\n");
        }
        balance += amount; 
    }
    double withdraw(double withD){
        if(withD <= 0){
            throw runtime_error("Withdrawal Amount Must be Positive!\n");
        }
        if(withD > balance) {
            throw runtime_error("Insufficient Funds!\n");
        }
        balance -= withD;
        return balance;
    }
};

// User Module
class User{
    private:
    int userID;
    string name;
    string pass;
    unsigned long long salt;
    Account account;
    static int userCounter;
    public:
    // Basic Constructor
    User(string n = "Guest", string password = "123", double initialBalance = 0.0)
        : userID(userCounter++), 
        name(n), pass(password), 
        salt(generateSalt()), 
        account(initialBalance) {
            pass = hashPassword(pass, salt);
    }
    // Restoring Constructor
    User(int id, string n, string password, unsigned long long savedSalt, double balance)
        : userID(id), 
        name(n), 
        pass(password), 
        salt(savedSalt), 
        account(balance) {
            if(userCounter <= id) { 
                userCounter = id + 1;
            }
    }
    int getUserID(){ return userID; }
    string getName(){ return name; }
    double getUserBal() { return account.getBal(); }
    void userDeposit(double amount){ account.deposit(amount); }
    double userWithdraw(double withD){ return account.withdraw(withD); }
    unsigned long long getSalt(){ 
        return salt;
    }
    bool checkPassword(const string &input){
        return hashPassword(input, salt) == pass;
    }
    string getPasswordHash() { 
        return pass;
    }
};
// Static Members Declarations (SMD)
int User::userCounter = 1;

// User Linked List
class UserLinkedList{
    private: 
    class Node{
        public:
        User* user;
        Node* next;
        Node(User* u): user(u), next(nullptr) {}
    };
    Node* head;
    Node* tail;
    public:
    UserLinkedList(): head(nullptr), tail(nullptr) {}
    bool empty() const { return head == nullptr; }
    void push_back(User* user){
        Node* newNode = new Node(user);
        if(empty()){
            head = tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
    }
    int size() const {
        int count = 0;
        Node* current = head;
        while(current){
            count++;
            current = current->next;
        }
        return count;
    }
    void pop_back(){
        if(empty()) return;
        if(head == tail){
            delete head;
            head = tail = nullptr;
        } else {
            Node* current = head;
            while(current->next != tail){
                current = current->next;
            }
            delete tail;
            tail = current;
            tail->next = nullptr;
        }
    }
    template <typename Function>
    void forEach(Function action) {
        Node* current = head;
        while(current != nullptr){
            action(current->user);
            current = current->next;
        }
    }
    void destruct(){
        while(!empty()){
            Node* next = head->next;
            delete head->user;
            delete head;
            head = next;
        }
    }
    ~UserLinkedList() { destruct(); }
};

// Represents an Individual Order
class Order{
    private:
    int orderID;
    User* user;
    
    double price;
    int shares;
    int remainingShares;
    
    int sequenceNumber;
    bool active;
    
    static int idCounter;
    static int sequenceCounter;
    
    public:
    OrderType type;
    Order(User* user, 
        OrderType type,
        double price, 
        int shares
    ):  user(user),
        type(type),
        price(price),
        shares(shares),
        sequenceNumber(sequenceCounter++),
        orderID(idCounter++),
        remainingShares(shares),
        active(true) {}
    Order(User* user, 
        OrderType type, 
        double price,
        int shares, 
        int id, 
        int sequence,
        int remaining, 
        bool isActive
    ): user(user),
      type(type),
      price(price),
      shares(shares),
      sequenceNumber(sequence),
      orderID(id),
      remainingShares(remaining),
      active(isActive) {
        if(idCounter <= id)
            idCounter = id + 1;
        if(sequenceCounter <= sequence)
            sequenceCounter = sequence + 1;
    }
    bool isActive() const { return active == true; }
    void reduceShares(int decShares) {
        if(decShares > remainingShares || decShares <= 0){
            cout<<"Reduced Share Amount must not be greater than Remaining Shares!\n";
            return;
        }
        remainingShares -= decShares;
        // If Remaining Shares is 0, Mark Order as Inactive
        if(remainingShares == 0){
            active = false;
        }
    }
    void cancelOrder() { active = false; }
    void displayOrder() const {
        cout << "Order ID: "<<(type == OrderType::BUY ? "B" : "S")<<orderID << endl;
        cout << "Type: " << (type == OrderType::BUY ? "BUY" : "SELL") << endl;
        cout << "Price: " << price << endl;
        cout << "Original Shares: " << shares << endl;
        cout << "Remaining Shares: " << remainingShares << endl;
    }
    int getOrderID() const { return orderID; }
    double getPrice() const { return price;}
    int getRemainingShares() const { return remainingShares; }
    int getSequenceNumber() const { return sequenceNumber; }
    int getShares() const { return shares;}
    User* getUser() const { return user;} 
};
// Static Members Declarations (SMD)
int Order::idCounter = 100;
int Order::sequenceCounter = 1;

// // Represents an Executed Trade
class Trade{
    private:
    int tradeID;
    Order* buyOrderID;
    Order* sellOrderID;
    double executionPrice;
    int tradedShares;
    time_t executionTime;
    static int tradeCounter;
    public:
    Trade(Order* buy,
        Order* sell,
        double price,
        int quantity
    ):  buyOrderID(buy),
        sellOrderID(sell),
        tradedShares(quantity),
        executionPrice(price),
        executionTime(time(nullptr)),
        tradeID(tradeCounter++) {}
    Trade(Order* buy, 
        Order* sell, 
        double price,
        int quantity, 
        int id, 
        time_t timestamp
    ) : buyOrderID(buy),
        sellOrderID(sell),
        tradedShares(quantity),
        executionPrice(price),
        executionTime(timestamp),
        tradeID(id) {
        if(tradeCounter <= id)
            tradeCounter = id + 1;
    }
    int getTradeID() const { return tradeID; }
    Order* getBuyOrder() const {return buyOrderID; }
    Order* getSellOrder() const {return sellOrderID; }
    double getExecutionPrice() const { return executionPrice; }
    int getTradedShares() const { return tradedShares; }
    time_t getExecutionTime() const { return executionTime; }
    void displayTrade() const {
        cout<<"Trade ID: T"<<tradeID<<endl;
        cout<<"Buy Order: B"<<buyOrderID->getOrderID()<<endl;
        cout<<"Sell Order: S"<<sellOrderID->getOrderID()<<endl;
        cout<<"Execution Price: "<<executionPrice<<endl;
        cout<<"Traded Shares: "<<tradedShares<<endl;
    }
};
// Static Members Declarations (SMD)
int Trade::tradeCounter = 1; 

// Logs of All Trades
class TradeLog{
    private:
    // Private Node Structure (PNS)
    struct Node{
        public:
        Trade* trade;
        Node* next;
        Node(Trade* trade): trade(trade), next(nullptr) {}
    };
    public:
    Node* head;
    Node* tail;
    TradeLog(){ head = nullptr; tail = nullptr; }
    ~TradeLog() {
        Node* temp;
        while (head != nullptr) {
            temp = head;
            head = head->next;
            delete temp->trade; // Deletes Trade Object as well
            delete temp;
        }
    }
    bool isEmpty(){ return head == nullptr; }
    void push_front(Trade* trade){
        Node* newNode = new Node(trade);
        newNode->next = head;
        head = newNode;
        if(tail == nullptr){ tail = newNode; }
    }
    void push_back(Trade* trade){
        Node* newNode = new Node(trade);
        if(isEmpty()){
            head = tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
    }
    void display(){
        if(isEmpty()){
            printf("No Trades Available Yet!\n");
            return;
        }
        Node* temp = head;
        while(temp != nullptr){
            temp->trade->displayTrade();
            temp = temp->next;
        }
    }
    // For Each Function to Iterate Over Trades while saving
    template <typename Function>
    void forEach(Function action) const {
        Node* current = head;
        while (current != nullptr) {
            action(current->trade);
            current = current->next;
        }
    }
};

// Incoming Order Queue
class OrderQueue{
    private:
    // Private Node Structure (PNS)
    struct Node{
        public:
        Order* order;
        Node* next;
        Node(Order* order): order(order), next(nullptr){}
    };
    Node* front;
    Node* rear;
    public:
    // Constructor
    OrderQueue(){ front = rear = nullptr; }
    // Destructor
    ~OrderQueue(){ while(!isEmpty()){ 
        try{
            dequeue();
        } catch(runtime_error &e){
            cout<<"Error Occured: "<<e.what()<<endl;
        } 
    }}
    bool isEmpty(){ return front == nullptr; }
    void enqueue(Order* order){
        Node* newNode = new Node(order);
        if(isEmpty()){
            front = rear = newNode;
        } else {
            rear->next = newNode;
            rear = newNode;
        }
    }
    Order* dequeue(){
        if(isEmpty()){
            cout<<"Queue is Empty!\n";
            return nullptr;
        } else {
            Node* temp = front;
            Order* result = temp->order;
            front = front->next;
            if(front == nullptr){
                rear = nullptr;
            }
            delete temp;
            return result;
        }
    }
};

// Buy and Sell Priority Heaps
class OrderHeap{
    private:
        Order** heap;
        int capacity;
        int heapSize;
        OrderType type;
        // Check Higher Priority
        bool hasHigherPriority(Order* a, Order* b) const {
            if(a->getPrice() != b->getPrice()){
                if(type == OrderType::BUY)
                    return a->getPrice() > b->getPrice();
                return a->getPrice() < b->getPrice();    
            }
            return a->getSequenceNumber() < b->getSequenceNumber();
        }
        // Resize Heap (Doubles the Size)
        void resize(){
            capacity *= 2;
            Order** newHeap = new Order*[capacity];
            for(int i = 0; i < heapSize; i++){
                newHeap[i] = heap[i];
            }
            delete[] heap;
            heap = newHeap;
        }
    public:
    // Constructor
    OrderHeap(
        OrderType heapType,
        int initialCapacity = 10
    ) : capacity(initialCapacity),
        heapSize(0),
        type(heapType) {
            heap = new Order*[capacity];
    }
    // Destructor
    ~OrderHeap(){ delete[] heap; }
    void insertOrder(Order* order){
        if(heapSize == capacity)
            resize();
        heap[heapSize] = order;
        heapifyUp(heapSize);
        heapSize++;
    }
    Order* removeTop(){
        if(isEmpty()){
            cout<<"Heap is Empty!\n";
            return nullptr;
        }
        Order* removed = heap[0];
        heapSize--;
        if(heapSize > 0){
            heap[0] = heap[heapSize];
            heapifyDown(0);
        }
        return removed;
    }
    Order* getTop() const {
        if (isEmpty()){
            cout<<"Heap is Empty!\n";
            return nullptr;
        }
        return heap[0];
    }
    void heapifyUp(int index){
        while(index > 0){
            int parent = (index - 1) / 2;
            if(hasHigherPriority(heap[index], heap[parent])){
                swapItems(heap[index], heap[parent]);
                index = parent;
            } else { 
                break;
            }
        }
    }
    void heapifyDown(int index){
        while(true){
            int left = (2 * index) + 1;
            int right = (2 * index) + 2;
            int highest = index;
            if(left < heapSize && hasHigherPriority(heap[left], heap[highest]))
                highest = left;
            if(right < heapSize && hasHigherPriority(heap[right], heap[highest]))
                highest = right;
            if(highest != index){
                swapItems(heap[index], heap[highest]);
                index = highest;
            } else {
                break;
            }
        }
    }
    bool isEmpty() const { return heapSize == 0; }
};

// Order ID Lookup for cancelation of Order's
class HashTable {
private:
    // Private Node Structure (PNS)
    struct Node {
        Order* order;
        Node* next;
        Node(Order* o) {
            order = o;
            next = nullptr;
        }
    };
    static const int SIZE = 100;
    Node* table[SIZE];
    int hashFunction(int orderID) const {
        return orderID % SIZE;
    }
public:
    // Constructor
    HashTable(){
        for(int i = 0; i < SIZE; i++){ table[i] = nullptr; }
    }
    ~HashTable() {
        for(int i = 0; i < SIZE; i++) {
            Node* temp = table[i];
            while(temp != nullptr) {
                Node* next = temp->next;
                delete temp;
                temp = next;
            }
            table[i] = nullptr;
        }
    }
    // Hash Table Insertion
    void insert(Order* order){
        int index = hashFunction(order->getOrderID());
        Node* newNode = new Node(order);
        newNode->next = table[index];
        table[index] = newNode;
    }
    // Hash Table Search
    Order* search(int orderID) const {
        int index = hashFunction(orderID);
        Node* temp = table[index];
        while(temp != nullptr){
            if(temp->order->getOrderID() == orderID){
                return temp->order;
            }
            temp = temp->next;
        }
        return nullptr;
    }
    // Hash Table Remove
    // Removes the hashtable node only
    bool remove(int orderID){
        int index = hashFunction(orderID);
        Node* temp = table[index];
        Node* prev = nullptr;
        while (temp != nullptr) {
            if (temp->order->getOrderID() == orderID) {
                if (prev == nullptr) { table[index] = temp->next; }
                else { prev->next = temp->next; }
                delete temp;
                return true;
            }
            prev = temp;
            temp = temp->next;
        }
        return false;
    }
    // Hash Table Display (In Bucket Order)
    void display() const {
        for (int i = 0; i < SIZE; i++) {
            Node* temp = table[i];
            while (temp != nullptr) {
                temp->order->displayOrder();
                temp = temp->next;
            }
        }
    }
};

// Matches buy, sell orders & Stores Trade Logs
class MatchingEngine{
    private:
    OrderHeap* buyHeap;
    OrderHeap* sellHeap;
    public:
    TradeLog* tradeLog;
    MatchingEngine(){
        buyHeap = new OrderHeap(OrderType::BUY);
        sellHeap = new OrderHeap(OrderType::SELL);
        tradeLog = new TradeLog();
    }
    ~MatchingEngine(){ 
        delete buyHeap; 
        delete sellHeap;
        delete tradeLog;
    }
    void restoreOpenOrder(Order* order){
        if(!order->isActive() || order->getRemainingShares() <= 0) return;
        if(order->type == OrderType::BUY)
            buyHeap->insertOrder(order);
        else
            sellHeap->insertOrder(order);
    }
    void processOrder(Order* order, HashTable* table){
        // Check if Active or if 0 Shares
        if(!(order->isActive()) || order->getRemainingShares() <= 0) { return; } 
        // Check if Order is Buy Order
        if(order->type == OrderType::BUY){
            OrderQueue skipped;
            while(order->getRemainingShares() > 0 && !sellHeap->isEmpty()){
                Order* topSell = sellHeap->getTop();
                // If top is inactive, remove it 
                if(!topSell->isActive()){
                    sellHeap->removeTop();
                    continue;
                }
                // If Price Doesn't Match, Skip the Current Iteration
                if(order->getPrice() < topSell->getPrice()){
                    break;
                }
                // Skip Self Trading
                if(order->getUser() == topSell->getUser()){
                    skipped.enqueue(sellHeap->removeTop());
                    continue;
                }
                // Remove Top & Match Orders
                sellHeap->removeTop();
                matchOrders(order, topSell, OrderType::BUY);
                // Reinsert SELL if shares remain
                if ((topSell->getRemainingShares() > 0) && (topSell->isActive())){
                    sellHeap->insertOrder(topSell);
                } else {
                    table->remove(topSell->getOrderID());
                }
            }
            // Reinsert Skipped Orders Back into Sell Heap
            while(!skipped.isEmpty()){
                sellHeap->insertOrder(skipped.dequeue());
            }
            // Keep remaining BUY Shares in Buy Heap
            if(order->getRemainingShares() > 0 && order->isActive()){
                buyHeap->insertOrder(order);
            }
        }
        // Check if Order is Sell Order
        else if(order->type == OrderType::SELL){
            OrderQueue skipped;
            while(order->getRemainingShares() > 0 && !(buyHeap->isEmpty())){
                Order* topBuy = buyHeap->getTop();
                // If top is inactive, remove it 
                if(!topBuy->isActive()){
                    buyHeap->removeTop();
                    continue;
                }
                // If Price Doesn't Match, Skip the Current Iteration
                if(order->getPrice() > topBuy->getPrice()){
                    break;
                }
                // Skip Self Trading
                if(order->getUser() == topBuy->getUser()){
                    skipped.enqueue(buyHeap->removeTop());
                    continue;
                }
                // Remove Top & Match Orders
                buyHeap->removeTop();
                matchOrders(topBuy, order, OrderType::SELL);
                // Reinsert SELL if shares remain
                if ((topBuy->getRemainingShares() > 0) && (topBuy->isActive())){
                    buyHeap->insertOrder(topBuy);
                } else {
                    table->remove(topBuy->getOrderID());
                }
            }
            // Reinsert Skipped Orders Back into Buy Heap
            while(!skipped.isEmpty()){
                buyHeap->insertOrder(skipped.dequeue());
            }
            // Keep Remaining SELL Shares in Sell Heap
            if((order->getRemainingShares() > 0) && (order->isActive())) {
                sellHeap->insertOrder(order);
            }
        }
    }
    void matchOrders(Order* buy, Order* sell, OrderType type){
        int shareQuantity = minimum(buy->getRemainingShares(), sell->getRemainingShares());
        executeTrade(buy, sell, shareQuantity, type);
    }
    void executeTrade(Order* buy, Order* sell, int quantity, OrderType type){
        double price = (type == OrderType::BUY ? sell->getPrice() : buy->getPrice());
        buy->reduceShares(quantity);
        sell->reduceShares(quantity);
        addTrade(new Trade(buy, sell, price, quantity));
    }
    // Add Trade to TradeLog
    void addTrade(Trade* trade){
        tradeLog->push_back(trade);
    }
};

// Custom Linked List For Orders
class OrderLinkedList{
    private:
    class Node{
    public:
        Order* order;
        Node* next;
        Node(Order* o) : order(o), next(nullptr) {}
    };
    Node* head;
    Node* tail;
public:
    OrderLinkedList() : head(nullptr), tail(nullptr) {}
    bool empty() const { return head == nullptr; }
    void push_back(Order* order){
        Node* newNode = new Node(order);
        if(empty()){
            head = tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
   }
   int size() const {
        int count = 0;
        Node* current = head;
        while(current){
            count++;
            current = current->next;
        }
        return count;
    }
    void pop_back(){
        if(empty()) return;
        if(head == tail){
            delete head;
            head = tail = nullptr;
        } else {
            Node* current = head;
            while(current->next != tail){
                current = current->next;
            }
            delete tail;
            tail = current;
            tail->next = nullptr;
        }
    }
    Order* search(int orderID){
        Node* current = head;
        while(current){
            if(current->order->getOrderID() == orderID){
                return current->order;
            }
            current = current->next;
        }
        return nullptr;
    }
    template <typename Function>
    void forEach(Function action) {
        Node* current = head;
        while(current != nullptr){
            action(current->order);
            current = current->next;
        }
    }
    void destruct(){
        while(!empty()){
            Node* next = head->next;
            delete head->order;
            delete head;
            head = next;
        }
        tail = nullptr;
    }
    ~OrderLinkedList() { destruct(); }
};

// Handles Incoming Orders
class OrderManager{
    private:
    public:
    OrderQueue* incomingOrders;
    HashTable* orderTable;
    MatchingEngine* engine;
    OrderLinkedList allOrders;
    OrderManager(){
        incomingOrders = new OrderQueue();
        orderTable = new HashTable();
        engine = new MatchingEngine();
    }
    ~OrderManager(){ 
        delete incomingOrders; 
        delete orderTable; 
        delete engine;
        allOrders.destruct();
    }
    void restoreOrder(Order* order){
        allOrders.push_back(order);
        if(order->isActive() && order->getRemainingShares() > 0){
            orderTable->insert(order);
        }
        engine->restoreOpenOrder(order);
    }
    void placeBuyOrder(User* user, double price, int shares){
        if(price <= 0 || shares <= 0){
            cout<<"Price and Shares must be Positive!\n";
            return;
        }
        Order* newOrder = new Order(user, OrderType::BUY, price, shares);
        allOrders.push_back(newOrder);
        incomingOrders->enqueue(newOrder);
        orderTable->insert(newOrder);
        processPendingOrders();
    }
    void placeSellOrder(User* user, double price, int shares){
        if(price <= 0 || shares <= 0){
            cout<<"Price and Shares must be Positive!\n";
            return;
        }
        Order* newOrder = new Order(user, OrderType::SELL, price, shares);
        allOrders.push_back(newOrder);
        incomingOrders->enqueue(newOrder);
        orderTable->insert(newOrder);
        processPendingOrders();
    }
    void processPendingOrders(){
        // Keep Dequeuing Orders until Empty
        while(!incomingOrders->isEmpty()){
            Order* order = incomingOrders->dequeue();
            // Process Each Order
            engine->processOrder(order, orderTable);
            if(order->getRemainingShares() == 0){
                orderTable->remove(order->getOrderID());
            }
        }
    }
    bool cancelOrder(Order* order){
        if(order == nullptr || !order->isActive() || order->getRemainingShares() <= 0) {
            cout<<"Invalid Order for Cancellation!\n";
            return false;
        }
        orderTable->remove(order->getOrderID());
        order->cancelOrder();
        return true;
    }
    Order* findOrder(int orderID){
        return orderTable->search(orderID);
    }
    Order* findOrderInAllOrders(int orderID){
        return allOrders.search(orderID);
    }
};

// File Handler
class FileHandler{
    private:
    // Separator Between Data in Files
    char separator = '|';
    // File Paths
    string userFilePath = "users.txt";
    string orderFilePath = "orders.txt";
    string tradeFilePath = "trades.txt";
    
    // Helper Functions
    static int countSeparators(const string &line, char sep){
        int n = 0;
        for(size_t i = 0; i < line.size(); i++) { 
            if(line[i] == sep) {
                n++;
            }
        }
        return n;
    }

    public:
    // Save Users
    void saveUsers(UserLinkedList &users){
        ofstream file(userFilePath, ios::out | ios::trunc);
        if(!file.is_open()){
            printf("Could Not Open File!\n");
            return;
        }
        users.forEach([&](User* user) {
            file<<user->getUserID()<<separator
                <<user->getName()<<separator
                <<user->getPasswordHash()<<separator
                <<user->getSalt()<<separator
                <<fixed<<setprecision(4) 
                <<user->getUserBal()<<"\n";
        });
        file.close();
    }
    // Save Orders
    void saveOrders(OrderManager* manager){
        ofstream file(orderFilePath, ios::out | ios::trunc);
        if(!file.is_open()){
            printf("Could Not Open Orders File!\n");
            return;
        }
        manager->allOrders.forEach([&](Order* order) {
            file <<order->getOrderID()<<separator
                 <<order->getUser()->getUserID()<<separator
                 <<(order->type == OrderType::BUY ? "BUY" : "SELL")<<separator
                 << fixed << setprecision(4) 
                 << order->getPrice() << separator
                 <<order->getShares()<<separator
                 <<order->getRemainingShares()<<separator
                 <<order->getSequenceNumber()<<separator
                 <<order->isActive()<<"\n";
        });
        file.close();
    }
    // Save Trades
    void saveTrades(OrderManager* manager){
        ofstream file(tradeFilePath, ios::out | ios::trunc);
        if(!file.is_open()){
            printf("Could Not Open Trades File!\n");
            return;
        }
        manager->engine->tradeLog->forEach([&](Trade* trade) {
            file << trade->getTradeID() << separator
                 << trade->getBuyOrder()->getOrderID() << separator
                 << trade->getSellOrder()->getOrderID() << separator
                 << fixed << setprecision(4) 
                 << trade->getExecutionPrice() << separator
                 << trade->getTradedShares() << separator
                 << trade->getExecutionTime() << "\n";
        });
        file.close();
    }
    // Save All Data
    void saveData(UserLinkedList &users, OrderManager* manager) {
        saveUsers(users);
        saveOrders(manager);
        saveTrades(manager);
    }

    // Load Users
    void loadUsers(UserLinkedList &users){
        ifstream file(userFilePath);
        if(!file.is_open()){
            return;
        }
        string line;
        while(getline(file, line)){
            if(trimString(line).empty()) {
                continue;
            }
            if(countSeparators(line, separator) != 4){
                printf("Skipping Invalid User Data Format: %s\n", line.c_str());
                continue;
            }
            stringstream ss(line);
            string id, name, password, saltStr, balance;
            getline(ss, id, separator);
            getline(ss, name, separator);
            getline(ss, password, separator);
            getline(ss, saltStr, separator);
            getline(ss, balance, separator);
            try{
                int uid = stoi(id);
                unsigned long long s = stoull(saltStr);
                double bal = stod(balance);
                users.push_back(new User(uid, name, password, s, bal));
            } catch(const exception&){
                printf("Skipping Corrupt User Record: %s\n", line.c_str());
            }
        }
        file.close();
    }
    // Load Orders
    void loadOrders(OrderManager* manager, UserLinkedList &users){
        ifstream file(orderFilePath);
        if(!file.is_open()){
            return;
        }
        string line;
        while(getline(file, line)){
            if(trimString(line).empty()) {
                continue;
            }
            if(countSeparators(line, separator) != 7){
                printf("Skipping Invalid Order Data Format: %s\n", line.c_str());
                continue;
            }
            stringstream ss(line);
            string id, userID, type, price, shares, remaining, sequence, active;
            getline(ss, id, separator);
            getline(ss, userID, separator);
            getline(ss, type, separator);
            getline(ss, price, separator);
            getline(ss, shares, separator);
            getline(ss, remaining, separator);
            getline(ss, sequence, separator);
            getline(ss, active, separator);
            try{
                int oid = stoi(id), uid = stoi(userID);
                double p = stod(price);
                int sh = stoi(shares), rem = stoi(remaining), seq = stoi(sequence);
                bool act = stoi(active) != 0;
                if((type != "BUY" && type != "SELL") || p <= 0 || sh <= 0 || rem < 0 || rem > sh) {
                    throw runtime_error("Invalid Values");
                }
                User* owner = nullptr;
                users.forEach([&](User* u){
                    if(owner == nullptr && u->getUserID() == uid) {
                        owner = u;
                    }
                });
                if(owner == nullptr) {
                    throw runtime_error("unknown user");
                }
                OrderType t = (type == "BUY") ? OrderType::BUY : OrderType::SELL;
                manager->restoreOrder(new Order(owner, t, p, sh, oid, seq, rem, act));
            } catch(const exception&){
                printf("Skipping Corrupt Order Record: %s\n", line.c_str());
            }
        }
        file.close();
    }
    // Load Trades
    void loadTrades(OrderManager* manager){
        ifstream file(tradeFilePath);
        if(!file.is_open()) {
            return;
        }
        string line;
        while(getline(file, line)){
            if(trimString(line).empty()) {
                continue;
            }
            if(countSeparators(line, separator) != 5){
                printf("Skipping Invalid Trade Data Format: %s\n", line.c_str());
                continue;
            }
            stringstream ss(line);
            string id, buyID, sellID, price, quantity, timestamp;
            getline(ss, id, separator);
            getline(ss, buyID, separator);
            getline(ss, sellID, separator);
            getline(ss, price, separator);
            getline(ss, quantity, separator);
            getline(ss, timestamp, separator);
            try{
                int tid = stoi(id), qty = stoi(quantity);
                double p = stod(price);
                time_t ts = static_cast<time_t>(stoll(timestamp));
                Order* b = manager->findOrderInAllOrders(stoi(buyID));
                Order* s = manager->findOrderInAllOrders(stoi(sellID));
                if(b == nullptr || s == nullptr || qty <= 0){
                    throw runtime_error("Invalid Trade Data");
                }
                manager->engine->tradeLog->push_back(new Trade(b, s, p, qty, tid, ts));
            } catch(const exception&){
                printf("Skipping Corrupt Trade Record: %s\n", line.c_str());
            }
        }
        file.close();
    }
    // Load All Data
    void loadData(UserLinkedList &users, OrderManager* manager) {
        loadUsers(users);
        loadOrders(manager, users);
        loadTrades(manager);
    }
};

// Coordinates Entire Engine
// Called from main()
class StockExchange{
    private:
    OrderManager* manager;
    FileHandler fileHandler;
    public:
    // Constructor
    StockExchange(){ manager = new OrderManager(); }
    // Destructor
    ~StockExchange(){ delete manager; }
    // Stock Exchange Main Menu
    void displayMenu(User* &loggedInUser, UserLinkedList &users){
        printf("\n===Welcome %s===\n", loggedInUser->getName().c_str());
        printf("\n===Balance: %f===\n", loggedInUser->getUserBal());
        int ch, shares, searchOID;
        double amount, price;
        bool flag;
        do{
            printf("1. Deposit\n");
            printf("2. Withdraw\n");
            printf("3. Create a Buy Order\n");
            printf("4. Create a Sell Order\n");
            printf("5. Display Open Orders\n");
            printf("6. Display Trade History\n");
            printf("7. Cancel Order\n");
            printf("8. Search Order by ID\n");
            printf("9. Log Out\n");
            ch = readInt("Enter Choice: ", 1, 9);
            flag = false;
            switch (ch){
            case 1:
                amount = enterAmount("Enter Amount to Deposit: ");
                try{
                    loggedInUser->userDeposit(amount);
                    printf("%.4f Deposited! Balance: %.4f\n", amount, loggedInUser->getUserBal());
                    saveData(users);
                } catch(const runtime_error &e){
                    printf("Error Occured: %s", e.what());
                }
                break;
            case 2:
                amount = enterAmount("Enter Amount to Withdraw: ");
                try{
                    loggedInUser->userWithdraw(amount);
                    printf("%.4f Withdrawn! Balance: %.4f\n", amount, loggedInUser->getUserBal());
                    saveData(users);
                } catch(const runtime_error &e){
                    printf("Error Occured: %s", e.what());
                }
                break;
            case 3:
                enterPrice(price);
                enterShares(shares);
                manager->placeBuyOrder(loggedInUser, price, shares);
                printf("Buy Order Placed!\n");
                saveData(users);
                break;
            case 4:
                enterPrice(price);
                enterShares(shares);
                manager->placeSellOrder(loggedInUser, price, shares);
                printf("Sell Order Placed!\n");
                saveData(users);
                break;
            case 5:
                displayOpenOrders();
                break;
            case 6:
                displayTradeHistory();
                break;
            case 7: {
                searchOID = readInt("Enter Order ID (Digits Only): ", 0);
                Order* o = manager->findOrder(searchOID);
                if(o == nullptr || o->getUser() != loggedInUser){
                    printf("Order Not Found!\n");
                } else if(manager->cancelOrder(o)){
                    printf("Order Cancelled\n");
                    saveData(users);
                } else {
                    printf("Order could not be cancelled.\n");
                }
                break;
            }
            case 8: {
                searchOID = readInt("Enter Order ID (Digits Only): ", 0);
                Order* searchOrder = manager->findOrder(searchOID);
                if(searchOrder == nullptr || searchOrder->getUser() != loggedInUser){
                    printf("Order Not Found!\n");
                } else {
                    printf("Order Found!\n");
                    searchOrder->displayOrder();
                }
                break;
            }
            case 9:
                printf("Logging Out...\n");
                loggedInUser = nullptr;
                break;
            default:
                printf("Invalid Option! Try Again\n");
                break;
            }
        }while(ch != 9);
    }
    // Display All Open Orders 
    void displayOpenOrders(){ manager->orderTable->display(); }
    // Display Trade Logs
    void displayTradeHistory(){ manager->engine->tradeLog->display(); }
    // Load & Save Methods
    void loadData(UserLinkedList &users){ fileHandler.loadData(users, manager); }
    void saveData(UserLinkedList &users){ fileHandler.saveData(users, manager); }
};


// Forward Declarations
void mainMenu(StockExchange &exc, UserLinkedList &users);
void createAccount(UserLinkedList &users);
User* login(UserLinkedList &users);

int main(){
    srand(static_cast<unsigned int>(time(nullptr)));
    UserLinkedList users;
    {
        StockExchange exchange;
        exchange.loadData(users);
        mainMenu(exchange, users);
        exchange.saveData(users);
    }
    users.destruct();
    return 0;
}

// Main Starting Menu
void mainMenu(StockExchange &exc, UserLinkedList &users){
    int ch;
    User* loggedInUser = nullptr;
    do{
        printf("===WELCOME TO STOCK EXCHANGE===\n");
        printf("1. Login\n");
        printf("2. Create Account\n");
        printf("3. Exit\n");
        ch = readInt("Enter Choice: ", 1, 3);
        switch(ch){
            case 1: {
                loggedInUser = login(users);
                if ( loggedInUser != nullptr ) {
                    exc.displayMenu(loggedInUser, users);
                }
                break;
            }
            case 2:
                createAccount(users);
                exc.saveData(users);
                break;
            case 3:
                printf("Exiting...\n");
                break;
        }
    }while(ch != 3 && loggedInUser == nullptr);
    if(ch == 3) {
        return;
    }
    exc.displayMenu(loggedInUser, users);
}
// Register's a User
void createAccount(UserLinkedList &users){
    string n, p, cp;
    bool taken = false;
    // Username Input
    do{
    printf("Enter a Unique Username: ");
    getline(cin, n);
    taken = false;
    if(n.empty() || n.find('|') != string::npos){
        printf("Username Cant be Empty or Contain '|'.\n");
        taken = true;
    } else {
        users.forEach([&](User* u){
            if(toLower(u->getName()) == toLower(n)) {
                taken = true;
            }   
        });
        if (taken) { 
            printf("Username Already Taken!\n");
        }
    }
    }while(taken);
    // Password Input
    do{
        printf("Enter New Password: ");
        getline(cin, p);
        printf("Confirm Password: ");
        getline(cin, cp);
        if(cp != p){
            printf("Passwords Do Not Match!\n");
        } 
        else if(p.empty()){
            printf("Password Cannot Be Empty!\n");
            cp = p + "x"; // Force Looping
        } 
        else if(p.find('|') != string::npos){
            printf("Password Cannot Contain '|'\n");
            cp = p + "x"; // Force Looping
        }
    } while (cp != p);
    // Balance Input
    printf("Continue Without Balance to Initialize with 0.00\n");
    printf("Enter 0 to start with no balance.\n");
    double bal = roundTo4(readDouble("Enter Initial Balance: ", 0.0, 1000000000.0));
    User* newUser = new User(n, p, bal);
    users.push_back(newUser);
}
// Login a User
User* login(UserLinkedList &users){
    string n, p;
    int exitChoice;
    User* found = nullptr;
    do{
        printf("Enter Username: ");
        getline(cin, n);
        printf("Enter Password: ");
        getline(cin, p);
        users.forEach([&](User* u) {
            if(found == nullptr && toLower(u->getName()) == toLower(n) && u->checkPassword(p)){
                printf("Logged In!\n");
                found = u;
            }
        });
        if(found != nullptr){ 
            return found;
        }
        printf("Invalid Credentials\n");
        printf("1. Try Again\n");
        printf("2. Exit\n");
        exitChoice = readInt("Enter Choice: ", 1, 2);
        switch(exitChoice){
            case 1:
                break;
            case 2:
                return nullptr;
                break;
            default:
                break;
        }
    }while(true);
}