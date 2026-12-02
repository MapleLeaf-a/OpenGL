#pragma once

#include <string>

#include "ShaderBase.h"

class ComputeShader : public ShaderBase
{
public:
	ComputeShader(const std::string& compFilePath);
	~ComputeShader();

    void Dispatch(unsigned int groupsX, unsigned int groupsY, unsigned int groupsZ) const;
};

