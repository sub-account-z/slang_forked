// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "TidyConfig.h"

#include "TidyFactory.h"
#include <filesystem>

namespace fs = std::filesystem;

TidyConfig::TidyConfig() {
    checkConfigs.clkName = "clk_i";
    checkConfigs.clkNameRegexString = "clk\\S*|clock\\S*";
    checkConfigs.clkNameRegexPattern = std::regex(checkConfigs.clkNameRegexString);
    checkConfigs.resetName = "rst_ni";
    checkConfigs.resetIsActiveHigh = true;
    checkConfigs.inputPortSuffix = {"_i"};
    checkConfigs.outputPortSuffix = {"_o"};
    checkConfigs.inoutPortSuffix = {"_io"};
    checkConfigs.moduleInstantiationPrefix = "i_";
    checkConfigs.inputPortPrefix = {""};
    checkConfigs.outputPortPrefix = {""};
    checkConfigs.inoutPortPrefix = {""};

    auto styleChecks = std::unordered_map<std::string, CheckOptions>();
    styleChecks.emplace("ActiveLowSignalName", CheckOptions());
    styleChecks.emplace("AlwaysCombBlockNamed", CheckOptions());
    styleChecks.emplace("AlwaysCombNonBlocking", CheckOptions());
    styleChecks.emplace("AlwaysFFBlocking", CheckOptions());
    styleChecks.emplace("AsyncSignalName", CheckOptions());
    styleChecks.emplace("BitTypeSignalUsage", CheckOptions());
    styleChecks.emplace("CheckSwappedIndex", CheckOptions());
    styleChecks.emplace("CheckSynthPragma", CheckOptions());
    styleChecks.emplace("ChkCarriageReturn", CheckOptions());
    styleChecks.emplace("DiffTimescaleUsed", CheckOptions());
    styleChecks.emplace("EnforceModuleInstantiationPrefix", CheckOptions());
    styleChecks.emplace("EnforcePortPrefix", CheckOptions());
    styleChecks.emplace("EnforcePortSuffix", CheckOptions());
    styleChecks.emplace("ExplicitEnumBaseType", CheckOptions());
    styleChecks.emplace("FunctionFileName", CheckOptions());
    styleChecks.emplace("GenerateNamed", CheckOptions());
    styleChecks.emplace("HardCodedLiteralUsage", CheckOptions());
    styleChecks.emplace("ImproperRangeIndex", CheckOptions());
    styleChecks.emplace("InstanceName", CheckOptions());
    styleChecks.emplace("InstanceNameLength", CheckOptions());
    styleChecks.emplace("InterfaceNameConflicts", CheckOptions());
    styleChecks.emplace("InterfaceWithoutModport", CheckOptions());
    styleChecks.emplace("LINTMultiassignNoblockingSignal", CheckOptions());
    styleChecks.emplace("LintW107StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW110ExplicitPortConnectionStyle", CheckOptions());
    styleChecks.emplace("LintW116StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW121NamingConvention", CheckOptions());
    styleChecks.emplace("LintW123StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW126StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW127StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW128StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW129StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW143StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW154StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW163StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW164aStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW164bStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW164cStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW167OutputPortSanity", CheckOptions());
    styleChecks.emplace("LintW182cStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW182gStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW182hStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW182kStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW182nStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW187StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW188StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW189LexicalAndPragmaStyle", CheckOptions());
    styleChecks.emplace("LintW192StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW193StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW19StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW208LexicalAndPragmaStyle", CheckOptions());
    styleChecks.emplace("LintW210StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW215StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW224StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW239StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW240StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW241StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW243StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW250StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW263StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW287bOutputPortSanity", CheckOptions());
    styleChecks.emplace("LintW287cStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW289StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW293StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW294StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW295StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW306StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW307StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW308StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW311StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW312StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW314StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW316StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW317StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW323StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW326StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW337StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW339aStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW345StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW346StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW34StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW352StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW362StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW398StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW414ProceduralAssignmentStyle", CheckOptions());
    styleChecks.emplace("LintW415aStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW421ProceduralAssignmentStyle", CheckOptions());
    styleChecks.emplace("LintW424StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW425StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW426StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW427StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW430StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW453StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW468StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW479StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW480StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW481aStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW481bStructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW484StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW490StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW491StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW495StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW497StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW498StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW499StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW504StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW505StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW546StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW561StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW576StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW66StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW69StructuralGuideline", CheckOptions());
    styleChecks.emplace("LintW88StructuralGuideline", CheckOptions());
    styleChecks.emplace("LowToHighPackedRange", CheckOptions());
    styleChecks.emplace("NamedPortAssociation", CheckOptions());
    styleChecks.emplace("NoDotStarInPortConnection", CheckOptions());
    styleChecks.emplace("NoDotVarInPortConnection", CheckOptions());
    styleChecks.emplace("NoExpressionInPortConnection", CheckOptions());
    styleChecks.emplace("NoImplicitPortNameInPortConnection", CheckOptions());
    styleChecks.emplace("NoLegacyGenerate", CheckOptions());
    styleChecks.emplace("NoOldAlwaysSyntax", CheckOptions());
    styleChecks.emplace("NoWriteToInputPort", CheckOptions());
    styleChecks.emplace("NonBlockAssign", CheckOptions());
    styleChecks.emplace("OnlyANSIPortDecl", CheckOptions());
    styleChecks.emplace("PragmaComments", CheckOptions());
    styleChecks.emplace("ReserveName", CheckOptions());
    styleChecks.emplace("ReserveNameSystemVerilog", CheckOptions());
    styleChecks.emplace("ReserveNameV2K", CheckOptions());
    styleChecks.emplace("STARC0211110NamingConvention", CheckOptions());
    styleChecks.emplace("STARC021111NamingConvention", CheckOptions());
    styleChecks.emplace("STARC021114NamingConvention", CheckOptions());
    styleChecks.emplace("STARC021117NamingConvention", CheckOptions());
    styleChecks.emplace("STARC021121aNamingConvention", CheckOptions());
    styleChecks.emplace("STARC021121bNamingConvention", CheckOptions());
    styleChecks.emplace("STARC021133NamingConvention", CheckOptions());
    styleChecks.emplace("STARC021143NamingConvention", CheckOptions());
    styleChecks.emplace("STARC021211aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021212StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021316StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021317StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021321aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021431aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021431bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021432StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021434StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021614StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC021621StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC0221014aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC0221014bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC0221014cStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC0221015aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC0221032aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC0221032cStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC0221114StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022146aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022146bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022223bProceduralAssignmentStyle", CheckOptions());
    styleChecks.emplace("STARC022312aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022312bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022312cStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022316StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022331StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022332StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022351StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022361StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022413StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022414StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022415StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022512StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022514StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022515aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022516StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022517StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022518StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022519StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022713aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022834aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022834bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022841aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022841bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022912aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022912bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022912cStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC022912dStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC023134aStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC023314bStructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC023322StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC023323StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC023331StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC023362StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC051111NamingConvention", CheckOptions());
    styleChecks.emplace("STARC051113NamingConvention", CheckOptions());
    styleChecks.emplace("STARC051115NamingConvention", CheckOptions());
    styleChecks.emplace("STARC1149StructuralGuideline", CheckOptions());
    styleChecks.emplace("STARC2112StructuralGuideline", CheckOptions());
    styleChecks.emplace("TaskFileName", CheckOptions());
    styleChecks.emplace("TwoStateData", CheckOptions());
    styleChecks.emplace("TypedefStructureStyle", CheckOptions());
    checkKinds.insert({slang::TidyKind::Style, styleChecks});

    auto synthesisChecks = std::unordered_map<std::string, CheckOptions>();
    synthesisChecks.emplace("AMSKeyword", CheckOptions());
    synthesisChecks.emplace("AlwaysCombinationalExhaustive", CheckOptions());
    synthesisChecks.emplace("AlwaysFFAssignmentOutsideConditional", CheckOptions());
    synthesisChecks.emplace("AssignmentToOneBit", CheckOptions());
    synthesisChecks.emplace("AutomaticFunctionTask", CheckOptions());
    synthesisChecks.emplace("BadimplicitSM1", CheckOptions());
    synthesisChecks.emplace("BadimplicitSM2", CheckOptions());
    synthesisChecks.emplace("BadimplicitSM4", CheckOptions());
    synthesisChecks.emplace("BitOrder", CheckOptions());
    synthesisChecks.emplace("Bothedges", CheckOptions());
    synthesisChecks.emplace("CastSignedIndex", CheckOptions());
    synthesisChecks.emplace("CheckDelayTimescale", CheckOptions());
    synthesisChecks.emplace("ChkSensitivityExpressionPar", CheckOptions());
    synthesisChecks.emplace("ChkUndefinedMacro", CheckOptions());
    synthesisChecks.emplace("ClockPhase", CheckOptions());
    synthesisChecks.emplace("ClockSignalInSensitivityList", CheckOptions());
    synthesisChecks.emplace("CombinationalLoop", CheckOptions());
    synthesisChecks.emplace("ComplexExpression", CheckOptions());
    synthesisChecks.emplace("ConcatenationUnsizedNumbers", CheckOptions());
    synthesisChecks.emplace("DefaultState", CheckOptions());
    synthesisChecks.emplace("DirectiveCheck", CheckOptions());
    synthesisChecks.emplace("DisallowCaseX", CheckOptions());
    synthesisChecks.emplace("DisallowCaseZ", CheckOptions());
    synthesisChecks.emplace("RequireResetBranchesInAlwaysFF", CheckOptions());
    synthesisChecks.emplace("DisallowTimeArr", CheckOptions());
    synthesisChecks.emplace("DisallowUnknownInCase", CheckOptions());
    synthesisChecks.emplace("DisallowXInCaseZ", CheckOptions());
    synthesisChecks.emplace("DriverLoadConnectivity", CheckOptions());
    synthesisChecks.emplace("DuplicateCase", CheckOptions());
    synthesisChecks.emplace("DuplicateCaseLabel", CheckOptions());
    synthesisChecks.emplace("EnumOutOfRangeCast", CheckOptions());
    synthesisChecks.emplace("EnumStateDecl", CheckOptions());
    synthesisChecks.emplace("EventControlInRHS", CheckOptions());
    synthesisChecks.emplace("ExpressionParen", CheckOptions());
    synthesisChecks.emplace("GenvarUsage", CheckOptions());
    synthesisChecks.emplace("GroupOFAssignment", CheckOptions());
    synthesisChecks.emplace("ImplicitParameterImports", CheckOptions());
    synthesisChecks.emplace("Infiniteloop", CheckOptions());
    synthesisChecks.emplace("InvalidEdgeSignalUsage", CheckOptions());
    synthesisChecks.emplace("LintW120UnusedDeclaration", CheckOptions());
    synthesisChecks.emplace("LintW122LLatchSensitivityList", CheckOptions());
    synthesisChecks.emplace("LintW122CombinationalSensitivityList", CheckOptions());
    synthesisChecks.emplace("LintW159ConstantCondition", CheckOptions());
    synthesisChecks.emplace("LintW175UnusedParameter", CheckOptions());
    synthesisChecks.emplace("LintW18LatchInference", CheckOptions());
    synthesisChecks.emplace("LintW190UnusedDeclaration", CheckOptions());
    synthesisChecks.emplace("LintW191UnusedFunction", CheckOptions());
    synthesisChecks.emplace("LintW245SuspiciousSensitivityList", CheckOptions());
    synthesisChecks.emplace("LintW336LBlockingAssignmentToLatchOutput", CheckOptions());
    synthesisChecks.emplace("LintW391ClockingSignalSemantics", CheckOptions());
    synthesisChecks.emplace("LintW392MixedResetPolarity", CheckOptions());
    synthesisChecks.emplace("LintW395ResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("LintW415TristateUsage", CheckOptions());
    synthesisChecks.emplace("LintW422MultipleClocksInEventControl", CheckOptions());
    synthesisChecks.emplace("LintW423PartSelectRangeValidity", CheckOptions());
    synthesisChecks.emplace("LintW428LTaskInSequentialAlways", CheckOptions());
    synthesisChecks.emplace("LintW429TaskInSequentialBlock", CheckOptions());
    synthesisChecks.emplace("LintW442aLAsyncAlwaysFirstIf", CheckOptions());
    synthesisChecks.emplace("LintW442aResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("LintW442bLAsyncResetCondition", CheckOptions());
    synthesisChecks.emplace("LintW442bResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("LintW442cResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("LintW442fResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("LintW448ResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("LintW449LLatchEnableExpression", CheckOptions());
    synthesisChecks.emplace("LintW450LMultiBitLatchEnable", CheckOptions());
    synthesisChecks.emplace("LintW456aSuspiciousSensitivityList", CheckOptions());
    synthesisChecks.emplace("LintW464UnrecognizedSynthesisDirective", CheckOptions());
    synthesisChecks.emplace("LintW467CaseAndControlFlowSafety", CheckOptions());
    synthesisChecks.emplace("LintW486ShiftOverflow", CheckOptions());
    synthesisChecks.emplace("LintW494UnusedInoutPort", CheckOptions());
    synthesisChecks.emplace("LintW496aTristateUsage", CheckOptions());
    synthesisChecks.emplace("LintW496bTristateUsage", CheckOptions());
    synthesisChecks.emplace("LintW502SuspiciousSensitivityList", CheckOptions());
    synthesisChecks.emplace("LintW527DanglingElse", CheckOptions());
    synthesisChecks.emplace("LintW528AssignedButNeverRead", CheckOptions());
    synthesisChecks.emplace("LintW541TristateUsage", CheckOptions());
    synthesisChecks.emplace("LintW551CaseAndControlFlowSafety", CheckOptions());
    synthesisChecks.emplace("LoopBeforeResetCheck", CheckOptions());
    synthesisChecks.emplace("LoopVariableFreeAssign", CheckOptions());
    synthesisChecks.emplace("MemConflict", CheckOptions());
    synthesisChecks.emplace("Mixedsenselist", CheckOptions());
    synthesisChecks.emplace("MultiOpInModule", CheckOptions());
    synthesisChecks.emplace("MultipleFilesCellDefine", CheckOptions());
    synthesisChecks.emplace("NegativeDelayValue", CheckOptions());
    synthesisChecks.emplace("NegativeOrEnumIndexUsage", CheckOptions());
    synthesisChecks.emplace("NestedCellDefine", CheckOptions());
    synthesisChecks.emplace("NoAssignX", CheckOptions());
    synthesisChecks.emplace("NoBitArray", CheckOptions());
    synthesisChecks.emplace("NoBusPartClock", CheckOptions());
    synthesisChecks.emplace("NoDisableInFunction", CheckOptions());
    synthesisChecks.emplace("NoDisableInTask", CheckOptions());
    synthesisChecks.emplace("NoLatchesOnDesign", CheckOptions());
    synthesisChecks.emplace("NoOutputPort", CheckOptions());
    synthesisChecks.emplace("NoRealFunction", CheckOptions());
    synthesisChecks.emplace("NoSignalCaseX", CheckOptions());
    synthesisChecks.emplace("NoVerilogPrims", CheckOptions());
    synthesisChecks.emplace("NoWidthInBasedNum", CheckOptions());
    synthesisChecks.emplace("NonConstCompare", CheckOptions());
    synthesisChecks.emplace("NonConstReset", CheckOptions());
    synthesisChecks.emplace("NonStaticMacro", CheckOptions());
    synthesisChecks.emplace("NonWireSignal", CheckOptions());
    synthesisChecks.emplace("NotInSensitivity", CheckOptions());
    synthesisChecks.emplace("OneModule", CheckOptions());
    synthesisChecks.emplace("OnePortLine", CheckOptions());
    synthesisChecks.emplace("OnlyAssignedOnReset", CheckOptions());
    synthesisChecks.emplace("OutputRegPortStyle", CheckOptions());
    synthesisChecks.emplace("ParameterInSensitivityList", CheckOptions());
    synthesisChecks.emplace("PartConnPort", CheckOptions());
    synthesisChecks.emplace("PartSelectRangeValidity", CheckOptions());
    synthesisChecks.emplace("PrimitiveGateBusConnection", CheckOptions());
    synthesisChecks.emplace("Readclock", CheckOptions());
    synthesisChecks.emplace("RedundantLogicalOp", CheckOptions());
    synthesisChecks.emplace("RegisterHasNoReset", CheckOptions());
    synthesisChecks.emplace("ResetFlop", CheckOptions());
    synthesisChecks.emplace("STARC021315aResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("STARC021315bResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("STARC021436ResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("STARC022222bSuspiciousSensitivityList", CheckOptions());
    synthesisChecks.emplace("STARC022223aSuspiciousSensitivityList", CheckOptions());
    synthesisChecks.emplace("STARC022362aResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("STARC022362bResetAndRegisterSemantics", CheckOptions());
    synthesisChecks.emplace("STARC052332bClockingSignalSemantics", CheckOptions());
    synthesisChecks.emplace("ResettableAlwaysFFStructure", CheckOptions());
    synthesisChecks.emplace("STARC2333ClockingSignalSemantics", CheckOptions());
    synthesisChecks.emplace("SameControlNDataNet", CheckOptions());
    synthesisChecks.emplace("SameDu", CheckOptions());
    synthesisChecks.emplace("ScopedVariableUsedBeforeDefine", CheckOptions());
    synthesisChecks.emplace("SelfDeterminedExpression", CheckOptions());
    synthesisChecks.emplace("SensitivityListRepeat", CheckOptions());
    synthesisChecks.emplace("SignalAssignX", CheckOptions());
    synthesisChecks.emplace("SignalAssignZ", CheckOptions());
    synthesisChecks.emplace("SignedUnsignedExpression", CheckOptions());
    synthesisChecks.emplace("SpareCaseExpressionBit", CheckOptions());
    synthesisChecks.emplace("TristateUsage", CheckOptions());
    synthesisChecks.emplace("UnConstrLoop", CheckOptions());
    synthesisChecks.emplace("UndrivenRange", CheckOptions());
    synthesisChecks.emplace("UniqueCase", CheckOptions());
    synthesisChecks.emplace("UniquePriorityIfWithoutElse", CheckOptions());
    synthesisChecks.emplace("UnrecSynthDir", CheckOptions());
    synthesisChecks.emplace("UnusedDeclaration", CheckOptions());
    synthesisChecks.emplace("UnusedSensitiveSignal", CheckOptions());
    synthesisChecks.emplace("UseDefine", CheckOptions());
    synthesisChecks.emplace("XilinxDoNotCareValues", CheckOptions());
    synthesisChecks.emplace("ZeroReplicationMultiplier", CheckOptions());
    checkKinds.insert({slang::TidyKind::Synthesis, synthesisChecks});
}

void TidyConfig::addSkipFile(const std::string& path) {
    skipFiles.push_back(fs::path(path).filename().string());
}

void TidyConfig::addSkipFile(const std::vector<std::string>& paths) {
    for (const auto& path : paths)
        skipFiles.push_back(fs::path(path).filename().string());
}

void TidyConfig::addSkipPath(const std::string& path) {
    skipPaths.push_back(fs::path(path).parent_path().string());
}

void TidyConfig::addSkipPath(const std::vector<std::string>& paths) {
    for (const auto& path : paths)
        skipPaths.push_back(fs::path(path).parent_path().string());
}

void TidyConfig::toggleAl(CheckStatus status) {
    for (auto& checkKind : checkKinds) {
        for (auto& check : checkKind.second)
            check.second.status = status;
    }
}

void TidyConfig::toggleGroup(slang::TidyKind kind, CheckStatus status,
                             std::optional<slang::DiagnosticSeverity> severity) {
    for (auto& check : checkKinds.at(kind)) {
        check.second.status = status;
        check.second.severity = severity;
    }
}

bool TidyConfig::toggleCheck(slang::TidyKind kind, const std::string& checkName, CheckStatus status,
                             std::optional<slang::DiagnosticSeverity> severity) {
    auto registeredChecks = Registry::getRegisteredChecks();
    if (std::find(registeredChecks.begin(), registeredChecks.end(), checkName) ==
        registeredChecks.end()) {
        return false;
    }

    auto& checkNames = checkKinds.at(kind);
    // Check that checker name is presence at target group
    if (checkNames.count(checkName)) {
        checkNames.at(checkName).status = status;
        checkNames.at(checkName).severity = severity;
        return true;
    }

    return false;
}

bool TidyConfig::isCheckEnabled(slang::TidyKind kind, const std::string& checkName) const {
    return checkKinds.at(kind).at(checkName).status == CheckStatus::ENABLED;
}

auto TidyConfig::getCheckSeverity(slang::TidyKind kind, const std::string& checkName) const
    -> std::optional<slang::DiagnosticSeverity> {
    return checkKinds.at(kind).at(checkName).severity;
}
