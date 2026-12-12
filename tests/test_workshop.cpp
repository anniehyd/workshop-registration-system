#include <stdexcept>

#include "InPersonWorkshop.h"
#include "OnlineWorkshop.h"
#include "TestUtil.h"

static const Student S1 = makeStudent("S1");
static const Student S2 = makeStudent("S2");
static const Student S3 = makeStudent("S3");
static const Student S4 = makeStudent("S4");
static const Student S5 = makeStudent("S5");

static void testNewInPersonWorkshop() {
    InPersonWorkshop w("W01", "Git", 2);
    CHECK(w.getType() == WorkshopType::InPerson);
    CHECK_EQ(w.getTypeName(), std::string("In-person"));
    CHECK(w.hasSeatLimit());
    CHECK_EQ(w.getCapacity(), 2);
    CHECK_EQ(w.getRemainingSeats(), 2);
    CHECK(!w.isFull());
    CHECK(w.getWaitlist().empty());
    CHECK(w.getPolicy() != nullptr && w.getPolicy()->getType() == WaitlistPolicyType::FirstComeFirstServed);
}

static void testZeroCapacityThrows() {
    bool threw = false;
    try {
        InPersonWorkshop w("W01", "Git", 0);
        (void)w;
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

static void testFillUp() {
    InPersonWorkshop w("W01", "Git", 2);
    CHECK(w.addConfirmed(S1));
    CHECK(w.addConfirmed(S2));
    CHECK(!w.addConfirmed(S3));
    CHECK(w.isFull());
    CHECK_EQ(w.getRemainingSeats(), 0);
}

static void testDuplicateStudent() {
    InPersonWorkshop w("W01", "Git", 3);
    CHECK(w.addConfirmed(S1));
    CHECK(!w.addConfirmed(S1));
    CHECK_EQ(w.addToWaitlist(S1), 0);
    CHECK_EQ(w.getConfirmedCount(), 1);
}

static void testWaitlistPositions() {
    InPersonWorkshop w("W01", "Git", 1);
    w.addConfirmed(S1);
    CHECK_EQ(w.addToWaitlist(S3), 1);
    CHECK_EQ(w.addToWaitlist(S4), 2);
    CHECK_EQ(w.getWaitlistPosition("S4"), 2);
    CHECK_EQ(w.getWaitlistPosition("S9"), 0);
}

static void testRemoveMiddleOfWaitlist() {
    InPersonWorkshop w("W01", "Git", 1);
    w.addConfirmed(S1);
    w.addToWaitlist(S3);
    w.addToWaitlist(S4);
    w.addToWaitlist(S5);
    CHECK(w.removeFromWaitlist("S4"));
    CHECK_EQ(w.getWaitlistPosition("S3"), 1);
    CHECK_EQ(w.getWaitlistPosition("S5"), 2);
    CHECK(!w.removeFromWaitlist("S4"));
}

static void testPromote() {
    InPersonWorkshop w("W01", "Git", 2);
    w.addConfirmed(S1);
    w.addConfirmed(S2);
    w.addToWaitlist(S3);
    w.addToWaitlist(S4);
    CHECK(w.removeConfirmed("S1"));
    CHECK_EQ(w.promoteFromWaitlist(), std::string("S3"));
    CHECK(w.isConfirmed("S3"));
    CHECK(w.getConfirmed().back().getStatus() == RegistrationStatus::Confirmed);
    CHECK_EQ(w.getWaitlistPosition("S4"), 1);
    CHECK(w.isFull());
}

static void testPromoteEdgeCases() {
    InPersonWorkshop empty("W01", "Git", 2);
    CHECK_EQ(empty.promoteFromWaitlist(), std::string(""));

    InPersonWorkshop full("W02", "Git", 1);
    full.addConfirmed(S1);
    full.addToWaitlist(S2);
    CHECK_EQ(full.promoteFromWaitlist(), std::string(""));
    CHECK_EQ(full.getWaitlist().size(), static_cast<std::size_t>(1));
}

static void testHasStudent() {
    InPersonWorkshop w("W01", "Git", 1);
    w.addConfirmed(S1);
    w.addToWaitlist(S2);
    CHECK(w.hasStudent("S1"));
    CHECK(w.hasStudent("S2"));
    CHECK(!w.hasStudent("S9"));
}

static void testRestoreWaitlistedKeepsStoredOrder() {
    // Loading from file appends in stored order even under the Priority policy.
    InPersonWorkshop w("W01", "Git", 1, WaitlistPolicyType::Priority);
    w.addConfirmed(S1);
    CHECK(w.restoreWaitlisted(makeStudent("A", 1)));
    CHECK(w.restoreWaitlisted(makeStudent("B", 4)));
    CHECK(!w.restoreWaitlisted(makeStudent("B", 4)));
    CHECK_EQ(w.getWaitlistPosition("A"), 1);
    CHECK_EQ(w.getWaitlistPosition("B"), 2);
}

static void testOnlineWorkshopNeverFull() {
    OnlineWorkshop w("W05", "Remote Python");
    CHECK(w.getType() == WorkshopType::Online);
    CHECK_EQ(w.getTypeName(), std::string("Online"));
    CHECK(!w.hasSeatLimit());
    CHECK_EQ(w.getCapacity(), kNoSeatLimit);
    CHECK_EQ(w.getRemainingSeats(), kNoSeatLimit);
    CHECK(w.getPolicy() == nullptr);
    for (const Student& s : makeStudents("O", 1500)) CHECK(w.addConfirmed(s));
    CHECK(!w.isFull());
    CHECK_EQ(w.getConfirmedCount(), 1500);
    // No waitlist, ever.
    CHECK_EQ(w.addToWaitlist(makeStudent("X")), 0);
    CHECK(!w.restoreWaitlisted(makeStudent("X")));
    CHECK(w.getWaitlist().empty());
    CHECK_EQ(w.getWaitlistPosition("O1"), 0);
    CHECK(!w.removeFromWaitlist("O1"));
    CHECK_EQ(w.promoteFromWaitlist(), std::string(""));
    CHECK(w.removeConfirmed("O1"));
    CHECK(!w.hasStudent("O1"));
}

static void testPolymorphicClone() {
    InPersonWorkshop in("W01", "Git", 1, WaitlistPolicyType::Priority);
    in.addConfirmed(S1);
    in.addToWaitlist(S2);
    OnlineWorkshop on("W02", "Remote");
    on.addConfirmed(S1);

    const Workshop& inBase = in;
    const Workshop& onBase = on;
    std::unique_ptr<Workshop> inCopy = inBase.clone();
    std::unique_ptr<Workshop> onCopy = onBase.clone();
    CHECK(inCopy->getType() == WorkshopType::InPerson);
    CHECK(onCopy->getType() == WorkshopType::Online);
    CHECK_EQ(inCopy->getWaitlistPosition("S2"), 1);
    CHECK(inCopy->getPolicy()->getType() == WaitlistPolicyType::Priority);
    CHECK(onCopy->isConfirmed("S1"));
    // The copy is independent of the original.
    inCopy->removeFromWaitlist("S2");
    CHECK_EQ(in.getWaitlistPosition("S2"), 1);
}

int main() {
    testNewInPersonWorkshop();
    testZeroCapacityThrows();
    testFillUp();
    testDuplicateStudent();
    testWaitlistPositions();
    testRemoveMiddleOfWaitlist();
    testPromote();
    testPromoteEdgeCases();
    testHasStudent();
    testRestoreWaitlistedKeepsStoredOrder();
    testOnlineWorkshopNeverFull();
    testPolymorphicClone();
    return testResult("test_workshop");
}
