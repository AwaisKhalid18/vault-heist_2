#ifndef VH_TESTS_TESTRUNNER_H
#define VH_TESTS_TESTRUNNER_H

#include <iostream>
#include <string>
#include "core/Validator.h"

// A very small harness. Section 7 asks for a test report showing test inputs, expected
// outputs and actual outputs, so every case prints all three whether it passes or fails —
// the report is the output of this program, not a separate document written by hand.
//
// No global counters: the runner is an object passed to each case.

namespace vh {

class TestRunner {
public:
    TestRunner() : caseNumber(0), checksRun(0), checksFailed(0), casesFailed(0),
                   currentCaseFailed(false) {}

    void beginCase(const std::string& title, const std::string& input) {
        if (caseNumber > 0) { closeCase(); }
        caseNumber = caseNumber + 1;
        currentCaseFailed = false;
        std::cout << "\n[" << caseNumber << "] " << title << "\n";
        std::cout << "    input     : " << input << "\n";
    }

    // The core assertion: expected and actual are both printed, always.
    void expectText(const std::string& what, const std::string& expected,
                    const std::string& actual) {
        bool ok = (expected == actual);
        checksRun = checksRun + 1;
        if (!ok) { checksFailed = checksFailed + 1; currentCaseFailed = true; }
        std::cout << "    expected  : " << what << " = " << expected << "\n";
        std::cout << "    actual    : " << what << " = " << actual
                  << (ok ? "   [PASS]" : "   [FAIL]") << "\n";
    }

    void expectTrue(const std::string& what, bool actual) {
        expectText(what, "true", actual ? "true" : "false");
    }

    void expectFalse(const std::string& what, bool actual) {
        expectText(what, "false", actual ? "true" : "false");
    }

    // Folds a Validator report in, so the Section 7.1 invariant checks are part of the same
    // pass/fail count as the expected-output comparisons.
    void absorb(const ValidationReport& report) {
        for (int i = 0; i < report.checkCount(); i = i + 1) {
            std::cout << "    validator : " << report.line(i) << "\n";
        }
        checksRun = checksRun + report.checkCount();
        if (!report.passed()) {
            checksFailed = checksFailed + report.failureCount();
            currentCaseFailed = true;
        }
    }

    void note(const std::string& text) {
        std::cout << "    note      : " << text << "\n";
    }

    void finish() {
        if (caseNumber > 0) { closeCase(); }
        std::cout << "\n";
        std::cout << "=========================================================\n";
        std::cout << "  cases   : " << caseNumber << ", failed " << casesFailed << "\n";
        std::cout << "  checks  : " << checksRun << ", failed " << checksFailed << "\n";
        std::cout << "  result  : " << (checksFailed == 0 ? "ALL TESTS PASSED"
                                                          : "FAILURES PRESENT") << "\n";
        std::cout << "=========================================================\n";
    }

    int exitCode() const { return checksFailed == 0 ? 0 : 1; }

private:
    void closeCase() {
        if (currentCaseFailed) { casesFailed = casesFailed + 1; }
    }

    int caseNumber;
    int checksRun;
    int checksFailed;
    int casesFailed;
    bool currentCaseFailed;
};

} // namespace vh

#endif
