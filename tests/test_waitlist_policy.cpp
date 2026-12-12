#include <vector>

#include "InPersonWorkshop.h"
#include "TestUtil.h"
#include "WaitlistPolicy.h"

static std::vector<std::string> waitlistIds(const Workshop& w) {
    std::vector<std::string> ids;
    for (const Registration& r : w.getWaitlist()) ids.push_back(r.getStudentId());
    return ids;
}

// Fills a capacity-1 workshop and then waitlists the given students in order.
static InPersonWorkshop fullWorkshop(WaitlistPolicyType policy, const std::vector<Student>& joiners,
                                     std::vector<int>* positions = nullptr) {
    InPersonWorkshop w("W01", "Clinic", 1, policy);
    w.addConfirmed(makeStudent("SEAT", 4));
    for (const Student& s : joiners) {
        const int position = w.addToWaitlist(s);
        if (positions) positions->push_back(position);
    }
    return w;
}

static void testSharedInstances() {
    const WaitlistPolicy& fcfs = WaitlistPolicy::get(WaitlistPolicyType::FirstComeFirstServed);
    const WaitlistPolicy& priority = WaitlistPolicy::get(WaitlistPolicyType::Priority);
    CHECK(fcfs.getType() == WaitlistPolicyType::FirstComeFirstServed);
    CHECK(priority.getType() == WaitlistPolicyType::Priority);
    CHECK_EQ(fcfs.getName(), std::string("First-Come-First-Served"));
    CHECK_EQ(priority.getName(), std::string("Priority"));
    CHECK(&fcfs == &WaitlistPolicy::get(WaitlistPolicyType::FirstComeFirstServed));
}

static void testFcfsAlwaysAppends() {
    std::vector<int> positions;
    const InPersonWorkshop w = fullWorkshop(WaitlistPolicyType::FirstComeFirstServed,
                                            {makeStudent("A", 1), makeStudent("B", 4), makeStudent("C", 2)}, &positions);
    CHECK(waitlistIds(w) == (std::vector<std::string>{"A", "B", "C"}));
    CHECK(positions == (std::vector<int>{1, 2, 3}));
}

static void testPriorityOrdersByClassYear() {
    std::vector<int> positions;
    // join order: A(1) B(2) C(4) D(3) E(4)
    const InPersonWorkshop w = fullWorkshop(WaitlistPolicyType::Priority,
                                            {makeStudent("A", 1), makeStudent("B", 2), makeStudent("C", 4),
                                             makeStudent("D", 3), makeStudent("E", 4)},
                                            &positions);
    // Highest class year first; C and E (both year 4) keep their join order.
    CHECK(waitlistIds(w) == (std::vector<std::string>{"C", "E", "D", "B", "A"}));
    CHECK(positions == (std::vector<int>{1, 1, 1, 2, 2}));  // position returned at the moment of joining
    CHECK_EQ(w.getWaitlistPosition("A"), 5);               // A was pushed back by every later joiner
}

static void testPriorityTieKeepsJoinOrder() {
    const InPersonWorkshop w = fullWorkshop(WaitlistPolicyType::Priority,
                                            {makeStudent("A", 3), makeStudent("B", 3), makeStudent("C", 3)});
    CHECK(waitlistIds(w) == (std::vector<std::string>{"A", "B", "C"}));
}

static void testPriorityPromotesHighestYear() {
    InPersonWorkshop w = fullWorkshop(WaitlistPolicyType::Priority,
                                      {makeStudent("A", 1), makeStudent("B", 2), makeStudent("C", 4)});
    CHECK(w.removeConfirmed("SEAT"));
    CHECK_EQ(w.promoteFromWaitlist(), std::string("C"));
    CHECK(waitlistIds(w) == (std::vector<std::string>{"B", "A"}));
    CHECK(w.removeConfirmed("C"));
    CHECK_EQ(w.promoteFromWaitlist(), std::string("B"));
}

static void testPriorityNeverRemovesConfirmedStudent() {
    // A senior joining the waitlist does not displace the first-year student who holds the seat.
    InPersonWorkshop w("W01", "Clinic", 1, WaitlistPolicyType::Priority);
    w.addConfirmed(makeStudent("FIRST_YEAR", 1));
    CHECK_EQ(w.addToWaitlist(makeStudent("SENIOR", 4)), 1);
    CHECK(w.isConfirmed("FIRST_YEAR"));
    CHECK_EQ(w.getWaitlistPosition("SENIOR"), 1);
}

static void testPriorityRemovalKeepsOrder() {
    InPersonWorkshop w = fullWorkshop(WaitlistPolicyType::Priority,
                                      {makeStudent("A", 1), makeStudent("B", 4), makeStudent("C", 2),
                                       makeStudent("D", 4)});
    CHECK(waitlistIds(w) == (std::vector<std::string>{"B", "D", "C", "A"}));
    CHECK(w.removeFromWaitlist("D"));
    CHECK(waitlistIds(w) == (std::vector<std::string>{"B", "C", "A"}));
}

int main() {
    testSharedInstances();
    testFcfsAlwaysAppends();
    testPriorityOrdersByClassYear();
    testPriorityTieKeepsJoinOrder();
    testPriorityPromotesHighestYear();
    testPriorityNeverRemovesConfirmedStudent();
    testPriorityRemovalKeepsOrder();
    return testResult("test_waitlist_policy");
}
