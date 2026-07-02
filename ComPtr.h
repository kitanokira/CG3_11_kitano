#pragma once
#include <wrl.h>

//Microsoft::WRL::を書かずに済む
template<typename T>
using ComPtr = Microsoft::WRL::ComPtr<T>;
