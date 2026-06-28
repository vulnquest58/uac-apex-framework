#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "core/execution_orchestrator.h"
#include "core/decision_engine.h"
#include "core/environment_module.h"
#include "core/risk_assessment.h"

using namespace UACApex;
using ::testing::Return;
using ::testing::_;

// ===========================================================================
// MOCKS
// ===========================================================================

class MockTechnique : public IElevationTechnique {
public:
    MOCK_METHOD(bool,            can_execute, (const ExecutionContext&), (const, override));
    MOCK_METHOD(ExecutionResult, execute,     (const ExecutionContext&), (override));
    MOCK_METHOD(void,            cleanup,     (),                        (override));
    MOCK_METHOD(std::string,     name,        (), (const, override));
    MOCK_METHOD(std::string,     version,     (), (const, override));
    MOCK_METHOD(std::string,     description, (), (const, override));
    MOCK_METHOD(int,  stealth_score,          (), (const, override));
    MOCK_METHOD(int,  reliability_score,      (), (const, override));
    MOCK_METHOD(std::vector<std::string>, requirements, (), (const, override));
};

class MockDecisionEngine : public DecisionEngine {
public:
    MOCK_METHOD(std::vector<IElevationTechnique*>, select_techniques,
        (const ExecutionContext&, const EnvironmentContext&), (override));
};

class MockEnvironmentModule : public EnvironmentAwarenessModule {
public:
    MOCK_METHOD(EnvironmentContext, gather_context, (), (override));
};

class MockRiskAssessor : public RiskAssessmentFramework {
public:
    MOCK_METHOD(int, assess_risk,
        (const EnvironmentContext&, const ExecutionContext&), (override));
};

// ===========================================================================
// FIXTURE
// ===========================================================================

class OrchestratorTest : public ::testing::Test {
protected:
    void SetUp() override {
        auto de  = std::make_unique<MockDecisionEngine>();
        auto em  = std::make_unique<MockEnvironmentModule>();
        auto ra  = std::make_unique<MockRiskAssessor>();

        mock_de  = de.get();
        mock_em  = em.get();
        mock_ra  = ra.get();

        orch = std::make_unique<ExecutionOrchestrator>(
            std::move(de), std::move(em), std::move(ra));

        ctx.target_command = L"cmd.exe";
        ctx.stealth_mode   = true;
        ctx.cleanup_after  = false;
        ctx.timeout_ms     = 5000;
        ctx.max_retries    = 2;
    }

    ExecutionContext ctx;
    MockDecisionEngine*             mock_de  = nullptr;
    MockEnvironmentModule*          mock_em  = nullptr;
    MockRiskAssessor*               mock_ra  = nullptr;
    std::unique_ptr<ExecutionOrchestrator> orch;
};

// ===========================================================================
// TESTS
// ===========================================================================

TEST_F(OrchestratorTest, PreFlight_SafeToProceed_WhenRiskLow) {
    EXPECT_CALL(*mock_em, gather_context()).WillOnce(Return(EnvironmentContext{}));
    EXPECT_CALL(*mock_ra, assess_risk(_, _)).WillOnce(Return(25));

    MockTechnique tech;
    EXPECT_CALL(tech, can_execute(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(tech, name()).WillRepeatedly(Return("mock_tech"));
    EXPECT_CALL(*mock_de, select_techniques(_, _))
        .WillOnce(Return(std::vector<IElevationTechnique*>{&tech}));

    auto report = orch->pre_flight_analysis(ctx);
    EXPECT_TRUE(report.is_safe_to_proceed);
    EXPECT_LT(report.risk_score, 70);
    EXPECT_EQ(report.selected_technique, "mock_tech");
}

TEST_F(OrchestratorTest, PreFlight_NotSafe_WhenRiskHigh) {
    EXPECT_CALL(*mock_em, gather_context()).WillOnce(Return(EnvironmentContext{}));
    EXPECT_CALL(*mock_ra, assess_risk(_, _)).WillOnce(Return(85));
    EXPECT_CALL(*mock_de, select_techniques(_, _))
        .WillOnce(Return(std::vector<IElevationTechnique*>{}));

    auto report = orch->pre_flight_analysis(ctx);
    EXPECT_FALSE(report.is_safe_to_proceed);
}

TEST_F(OrchestratorTest, Execute_Succeeds_WhenTechniqueWorks) {
    ExecutionResult success_result;
    success_result.success = true;
    success_result.technique_used = "mock_tech";

    MockTechnique tech;
    EXPECT_CALL(tech, can_execute(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(tech, execute(_)).WillOnce(Return(success_result));
    EXPECT_CALL(tech, name()).WillRepeatedly(Return("mock_tech"));

    EXPECT_CALL(*mock_em, gather_context()).WillRepeatedly(Return(EnvironmentContext{}));
    EXPECT_CALL(*mock_ra, assess_risk(_, _)).WillRepeatedly(Return(30));
    EXPECT_CALL(*mock_de, select_techniques(_, _))
        .WillRepeatedly(Return(std::vector<IElevationTechnique*>{&tech}));

    auto result = orch->execute(ctx);
    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.technique_used, "mock_tech");
}

TEST_F(OrchestratorTest, Execute_Retries_OnTechniqueFailure) {
    ExecutionResult fail{};
    fail.success = false;
    ExecutionResult ok{};
    ok.success = true;
    ok.technique_used = "mock_tech";

    MockTechnique tech;
    EXPECT_CALL(tech, can_execute(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(tech, execute(_))
        .WillOnce(Return(fail))
        .WillOnce(Return(ok));
    EXPECT_CALL(tech, name()).WillRepeatedly(Return("mock_tech"));

    EXPECT_CALL(*mock_em, gather_context()).WillRepeatedly(Return(EnvironmentContext{}));
    EXPECT_CALL(*mock_ra, assess_risk(_, _)).WillRepeatedly(Return(20));
    EXPECT_CALL(*mock_de, select_techniques(_, _))
        .WillRepeatedly(Return(std::vector<IElevationTechnique*>{&tech}));

    auto result = orch->execute(ctx);
    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.retry_count, 1);
}

TEST_F(OrchestratorTest, Execute_FallsBack_WhenAllFail) {
    ExecutionResult fail{};
    fail.success = false;

    MockTechnique tech;
    EXPECT_CALL(tech, can_execute(_)).WillRepeatedly(Return(true));
    EXPECT_CALL(tech, execute(_)).WillRepeatedly(Return(fail));
    EXPECT_CALL(tech, name()).WillRepeatedly(Return("mock_tech"));

    EXPECT_CALL(*mock_em, gather_context()).WillRepeatedly(Return(EnvironmentContext{}));
    EXPECT_CALL(*mock_ra, assess_risk(_, _)).WillRepeatedly(Return(30));
    EXPECT_CALL(*mock_de, select_techniques(_, _))
        .WillRepeatedly(Return(std::vector<IElevationTechnique*>{&tech}));

    auto result = orch->execute(ctx);
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.technique_used, "SAFE_MODE");
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
