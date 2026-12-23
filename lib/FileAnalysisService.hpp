#pragma once

#include "Artefact.hpp"
#include "BuildReport.hpp"

class FileAnalysisServiceI {
  public:
   // TODO в первой версии просто проверяем
   // если на пути есть файл - то build прошёл
   // если файл/папка непустая - то tests прошли
    BuildReport analyseArtefact(const Artefact& artefact);
};

std::unique_ptr<FileAnalysisServiceI> getFileAnalysisService();
