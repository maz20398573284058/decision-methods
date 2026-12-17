[declaration_full_2026-12-17 (1).md](https://github.com/user-attachments/files/36494266/declaration_full_2026-12-17.1.md)
**Declaration of AI Use**

- **Tools:** gemini
- **PURPOSE:** Формалізація задачі прийняття рішення (Варіант 7), структурування README.md, підготовка шаблону скрипта на Python та модульних тестів для перевірки допустимості альтернатив.
- **PROMPTS:** see /docs/prompts.md (commit: a1b2c3d). Key: Аналіз вимог здачі робіт -> формалізація задачі (Варіант 7) -> генерація Python-скрипта розрахунку й тестів -> оформлення README.md та інструкції завантаження на GitHub.
- **ADR/Artifacts:** ADR-01: використано кон'юнкцію обмежень бюджету й якості (c ≤ B та q ≥ q_min) без додавання різнорідних показників; пропущені значення якості (None) не замінюються нулем.
- **OWN CONTRIBUTION:** Організовано структуру репозиторію decision-methods/practice-01 на GitHub, завантажено дані та код, виправлено вкладеність папок, виконано ручну перевірку розрахунків та меж допуску.
- **VERIFICATION:** Ручний розрахунок предикатів та запасу за бюджетом/якістю, запуск 5 модульних тестів (unittest), перевірка чутливості при зміні порогу бюджету (B = 23, 24, 25, 28).
- **REFLECTION:** ШІ може генерувати базові дані замість специфічних значень варіанта або допускати неточності у шляхах. Усі пороги, межі та структура папок перевірено вручну й тестами.

_Generated with: Iskandarova-Mala, A. (2025). RAID-G (Responsible AI Declaration Generator): A practical instrument for documenting responsible student use of generative AI in higher education. https://steminist-ua.github.io/ai-academic-toolkit/raid-g_
