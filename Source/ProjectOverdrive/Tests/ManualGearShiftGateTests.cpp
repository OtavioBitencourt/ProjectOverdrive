#include "ManualGearShiftGate.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FManualGearShiftGateTest, "ProjectOverdrive.Input.ManualClutchGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FManualGearShiftGateTest::RunTest(const FString& Parameters)
{
	FManualGearShiftGate Gate;
	TestTrue(TEXT("Gear rejected without clutch"), Gate.Request(1, 5, 0.8f) == EManualShiftResult::ClutchRequired);
	Gate.ClutchInput = 1.0f;
	TestTrue(TEXT("Clutch pressed AFTER selection does not queue a shift"), Gate.Request(1, 5, 0.8f) == EManualShiftResult::Unchanged);
	TestTrue(TEXT("Returning to neutral with clutch is accepted"), Gate.Request(0, 5, 0.8f) == EManualShiftResult::Accepted);
	TestTrue(TEXT("Selecting first AFTER clutch is accepted"), Gate.Request(1, 5, 0.8f) == EManualShiftResult::Accepted);
	Gate.ClutchInput = 0.79f;
	TestTrue(TEXT("Partial clutch below threshold blocks second"), Gate.Request(2, 5, 0.8f) == EManualShiftResult::ClutchRequired);
	Gate.ClutchInput = 0.8f;
	TestTrue(TEXT("Threshold allows neutral"), Gate.Request(0, 5, 0.8f) == EManualShiftResult::Accepted);
	TestTrue(TEXT("Fifth supported"), Gate.Request(5, 5, 0.8f) == EManualShiftResult::Accepted);
	TestTrue(TEXT("Unsupported sixth blocked"), Gate.Request(6, 5, 0.8f) == EManualShiftResult::InvalidGear);
	TestTrue(TEXT("Reverse requires clutch too"), Gate.Request(-1, 5, 0.8f) == EManualShiftResult::Accepted);
	Gate.ClutchInput = 0.0f;
	TestTrue(TEXT("Even neutral cannot change gear without clutch"), Gate.Request(0, 5, 0.8f) == EManualShiftResult::ClutchRequired);
	return true;
}
#endif
