#pragma once
#include "PipelineDesc.h"

// パイプラインの種類ごとの「説明」を返す関数
// 実体は Definitions/ の中の .cpp にある(1種類につき1ファイル)
// 新しい種類を足すときは、ここに1行足して、Definitions/ に .cpp を作る
PipelineDesc MakeObject3DPipelineDesc();
PipelineDesc MakeSpritePipelineDesc();
PipelineDesc MakePrimitivePipelineDesc();
PipelineDesc MakeParticlePipelineDesc();
PipelineDesc MakeSkyPipelineDesc();
PipelineDesc MakeWaterPipelineDesc();
