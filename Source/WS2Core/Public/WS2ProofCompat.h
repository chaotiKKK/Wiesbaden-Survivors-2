#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Proof and diagnostic switches in runtime files are development-only.
// In Shipping builds they compile to a constant false or to a neutral format
// text that carries no proof word, so no proof flag name and no proof marker
// string reaches the binary. Editor and Development builds keep the exact
// original parsing and text.
#if UE_BUILD_SHIPPING
#define WS2_PROOF_FLAG(Name) false
#define WS2_PROOF_FLAG_ARGS(Args, Name) false
#define WS2_PROOF_VALUE(Name, OutValue) false
#define WS2_PROOF_VALUE_ARGS(Args, Name, OutValue) false
#define WS2_PROOF_TEXT(DevText, ...) __VA_ARGS__
#else
#define WS2_PROOF_FLAG(Name) FParse::Param(FCommandLine::Get(), TEXT(Name))
#define WS2_PROOF_FLAG_ARGS(Args, Name) FParse::Param(Args, TEXT(Name))
#define WS2_PROOF_VALUE(Name, OutValue) FParse::Value(FCommandLine::Get(), TEXT(Name), OutValue)
#define WS2_PROOF_VALUE_ARGS(Args, Name, OutValue) FParse::Value(Args, TEXT(Name), OutValue)
#define WS2_PROOF_TEXT(DevText, ...) DevText
#endif
