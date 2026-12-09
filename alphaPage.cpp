#include <iostream>
#include <string>
#include <mutex>
#include <memory>

int main(int argc, char** argv) {
    std::cout << "Hello World\n";

    // ADL (Argument Dependent Lookup) fact
    // This is what the statement above looks like without ADL
    // It means a compiler can find functions in a namespace without
    // you explicilty typing out the name space (e.g. std)
    // In this case the << operator would look like this below
    std::operator<<(std::cout, "Hello World\n"); // Without ADL!

    return 0;
}

// Copy and Swap
class String {
    char* str;
public:
    // returns manipulate a String (a=b)
    String& operator=(const String& b) {
        String temp(b);
        temp.swap(*this);

        return *this;
    }

    // noexcept prevents leaving callstack layer;
    void swap(String& s) noexcept {
        std::swap(this->str, s.str);
    }
};

// RAII (Resource Acquisition Is Initialization)
std::mutex m;

bool nice = true;

void f() {
    nice = false;
}

bool everything_ok() {
    return nice ? nice : !nice;
}

void bad() {
    m.lock(); // lock manually
    f();
    if(!everything_ok()) { // return early without ever unlocking
        return;
    }
    m.unlock(); // if never reach here then the mutex is never unlocked and your thread is permenantly locked
}

void good() {
    std::lock_guard<std::mutex> lk(m); // lock_guard cleans up once we exit the statement
    f();
    if(!everything_ok()) {
        return; // doesn't matter if exits here
    }
    // or here. lk will be released
}

// ------------------------------------------
// SEE PREVENT HEAVY PROGS FOR PIMPL IDIOM
// ------------------------------------------

// Non Virtual Interface Idiom

class Task {
public:
    virtual ~Task() = default;

    // Public non-virtual interface controls the shared steps
    void execute() {
        std::cout << "Starting task...\n";
        runStep();
        std::cout << "Finished task.\n\n";
    }

private:
    // Private virtual hook customized by derived classes
    // Virtual pretty much allows a method to be changed in the children.
    virtual void runStep() = 0;
};

class DownloadTask : public Task {
public:
    explicit DownloadTask(std::string file) : file_(std::move(file)) {}

private:
    std::string file_;

    void runStep() override {
        std::cout << "Downloading " << file_ << "\n";
    }
};

//passkey idiom

// We create PassKey as the passkey class
// which we use later to create another class.
template<typename T>
class PassKey {
    friend T;

    // We use explicit to prevent callers from by passing with {}
    explicit PassKey() = default;
    PassKey(const PassKey&) = default;
    // prevents operating like x = y.
    // Can't overwrite a PassKey object with another
    // PassKey Object
    PassKey& operator=(const PassKey&) = delete;
};

class Factory;

// Widget forces you to use PassKey with whatever class you are creating
// Widget with. PassKey is necessary.
// You cannot create Widget without passing a PassKey
// to it's constructor
class Widget {
private:
    int val;

public:
    // Pass the Factory object as the template
    // var to PassKey that way they become friends
    // use PassKey to create a new Widget object
    Widget(PassKey<Factory>, int value) : val(value) {};
};

class Factory {
public:
    // return a unique ptr that points to a new 
    // Widget object
    static std::unique_ptr<Widget> create(int value) {
        return std::make_unique<Widget>(PassKey<Factory>{}, value);
    }
};

/* ---------------------------------------------
 *      TEMPLATES (SMALL SECTION)
 * ---------------------------------------------
 */
// templates are used to put any type into a parameter
// syntax follows template first then whatever follows on the next line
// is the template
// ex:
template <typename T>
int getSize(const T& a) {
    return a.size();
}

// override just in case the user uses an number like an int or double
// rather than a container like a vector or priority queue
// however in this case only double would be caught since it need to be an EXACT match.
// int would not convert and neither would long long.
// they would run the previous getSize and throw an error.
void getSize(double a) {
    std::cout << "Not a container\n";
}

// Templates can house regular types. However templates are
// compile time features not run time features
// this means two things. 

// #1 trying to put dynamic variables in a template
// won't work (compile time error).

// #2 putting constant variables will work and is good for 
// unchainging containers or stack allocations.
// ex:
constexpr std::size_t BUFFER = 10000;

template <std::size_t N>
void setBuffer() {
    alignas(64) char arr[N]; // stack allocated buffer within method came from BUFFER var
    (void)arr;
}

/* ---------------------------------------------
 *                FRIEND SECTION
 * ---------------------------------------------
 */
// ClassC grabs the friend method and only the friend method declared in ClassA
// Cannot declare gotClassC until after ClassA is defined
class ClassA; 

class ClassC {
public:
    bool gotClassC(ClassA&);
};

class ClassA {
private:
    // ClassB gets access to ClassA's private items
    friend class ClassB;
    int a = 12;
    bool got = true;

    // outsideMet is a method that doesn't belong to ClassA
    // it has access to the entierty of classA's private items
    friend int outsideMet(ClassA&);

    bool hello() {
        std::cout << "Hello Private\n";
        return true;
    }

    // gotClassC belongs to ClassC but has access to all of ClassA's
    // private items
    friend bool ClassC::gotClassC(ClassA&);

public:
    bool helloPublic() {
        std::cout << "Hello Public\n";
        return true;
    }

    void insideMet(ClassA&);
};

// declares the friend method with access to private items
bool ClassC::gotClassC(ClassA& myA) {
    return myA.got;
}

// Able to directly access all of ClassA's private items via
// ClassA item as if they were public or within the object itself
class ClassB {
private:
    ClassA myA;
public:
    bool gotHello() {
        return myA.hello();
    }
};


// The friend method not apart of A but with access to 
// A's private items
int outsideMet(ClassA& myA) {
    return myA.a;
}

// A method of A declared outside of A
// Since it's a method of A it has access to
// A's private methods as if we were declaring it within
// A's bounds
void ClassA::insideMet(ClassA& myA) {
    myA.hello();
}

/* ---------------------------------------------
 *              PROTECTED SECTION
 * ---------------------------------------------
 */

// Protected doesn't need it's own code
// It's a simple concept explained in one line below.

// Protected allows derived classes to access the parent's class "private" items.

// ---------------------------------------------------------------------------------

// Standard library modification example
// custom object
class SomeObject {
public:
    std::string a = "This does something";

    // Custom swap method defined outside of SomeObject but is a friend of SomeObject
    friend void swap(SomeObject& a, SomeObject& b) {
        SomeObject tmp(std::move(a));
        a = std::move(b);
        b = std::move(tmp);
    }
};

// Technically not Necessary since SomeObject is the only parameter
// passed and swap is a friend of SomeObject therefore
// it can be passed outside without declaration specifically for only
// SomeObject. Will fail for anything else
void swap(SomeObject& a, SomeObject& b);

template<typename T>
void do_something(T& a, T& b) {
    // Brings std::swap into local scope so it is available as a fallback
    // if T has no custom swap in its associated namespace.
    using std::swap;
    // Unqualified call triggers both standard lookup (finding std::swap)
    // and ADL (finding a custom swap in T's associated namespace, such as
    // SomeObject's hidden friend). Because non-template functions beat
    // function templates in overload resolution, the custom swap wins for
    // SomeObject, while std::swap is used for types without one.
    swap(a, b);
}

/* ---------------------------------------------
 *    STANDARD LIBRARY SPECIALIZATION SECTION
 * ---------------------------------------------
 */

// custom User class
class User {
private:
    const int userNums = 100;
    // unique ptrs instead of raw new because
    // unique ptrs follow RAII (defined and show above)
    std::unique_ptr<User> userLst[100];

public:
    int id;
    std::string name;

    // initialize name and id. You have to otherwise we can't hash it
    // properly and I'm too lazy to think of some fancy way to do it
    User(std::string Name, int user_id) : name(Name), id(user_id) {};
    ~User() = default;
    // move constructor (User a = std::move(b))
    // no const cuz ur literally definitely modifying memory address
    User(User&& other) = delete;
    // copy constructor (User a = b)
    // const cuz no modify of other
    User(const User& other) = delete;
    // copy assignment (a=b)
    // const cuz no modify of other
    User& operator=(const User& other) = delete;

    // Did this cuz I was bored serves absolutely no purpose
    // for the example I'm trying to show
    int makeUsers() {
        for(int i = 0; i < 100; i++) {
            userLst[i] = std::make_unique<User>("user", i);
        }
    }
};

// we need this to be a template because well hash is a template
// but also because we are specializing hash to also take our class
// that way if we made say an unordered_map we can hash our class
template <>
class std::hash<User> {
public:
    std::size_t operator()(const User& a) {
        return std::hash<int>{}(a.id) ^ std::hash<string>{}(a.name) << 1;
    }
};