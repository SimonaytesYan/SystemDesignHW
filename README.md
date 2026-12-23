### Модули системы и их взаимодействие

1) **FileStoringService** - отвечает за локальное сохранение файлов
2) **FileAnalysisService** - отвечает за анализ и проверку посылки
3) **ReportBuildingService** - выводит build report в человекочитаемом виде
4) **AssignmentCheckOrchestrator** - занимается оркестрацией предыдущих трёх сервисов, предоставляя протое API для консольного интерфейса
5) **ComandLineInterface** - выбор 

### Язык предметной области:

* **assignment** - задание
* **submission** - факт сдачи
* **artefact** - сохранённый файл
* **build_report** - результат проверки