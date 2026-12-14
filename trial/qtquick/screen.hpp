#pragma once
#include "output.hpp"
#include <QImage>

void initialize();
QImage replay(trial::Moment, trial::Display, std::vector<trial::Frame>* frames = nullptr,
              bool advancing = false);
