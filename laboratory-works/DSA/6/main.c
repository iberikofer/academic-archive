#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

typedef struct {
  char lastName[64];
  int admissionYear;
  int specialtyCode;
} Student;

typedef struct {
  Student *items;
  size_t size;
  size_t capacity;
} StudentList;

typedef bool (*StudentPredicate)(const Student *s, const void *ctx);

static void studentListInit(StudentList *list) {
  list->items = NULL;
  list->size = 0;
  list->capacity = 0;
}

static void studentListReserve(StudentList *list, size_t newCap) {
  if (newCap <= list->capacity)
    return;
  Student *buf = (Student *)realloc(list->items, newCap * sizeof(Student));
  if (!buf) {
    fprintf(stderr, "Memory allocation error\n");
    exit(EXIT_FAILURE);
  }
  list->items = buf;
  list->capacity = newCap;
}

static void studentListPush(StudentList *list, const Student *s) {
  if (list->size == list->capacity) {
    size_t nextCap = list->capacity == 0 ? 16 : list->capacity * 2;
    studentListReserve(list, nextCap);
  }
  list->items[list->size++] = *s;
}

static void studentListFree(StudentList *list) {
  free(list->items);
  list->items = NULL;
  list->size = 0;
  list->capacity = 0;
}

static Student makeStudent(const char *name, int year, int spec) {
  Student s;
  snprintf(s.lastName, sizeof(s.lastName), "%s", name);
  s.admissionYear = year;
  s.specialtyCode = spec;
  return s;
}

typedef struct TreeNode {
  Student data;
  struct TreeNode *left;
  struct TreeNode *right;
} TreeNode;

typedef struct {
  TreeNode *root;
  size_t count;
} BinarySearchTree;

static TreeNode *createTreeNode(const Student *s) {
  TreeNode *node = (TreeNode *)malloc(sizeof(TreeNode));
  if (!node) {
    fprintf(stderr, "Memory allocation error\n");
    exit(EXIT_FAILURE);
  }
  node->data = *s;
  node->left = NULL;
  node->right = NULL;
  return node;
}

static TreeNode *insertTreeNode(TreeNode *node, const Student *s, bool *ok) {
  if (!node) {
    *ok = true;
    return createTreeNode(s);
  }
  int cmp = strcmp(s->lastName, node->data.lastName);
  if (cmp < 0)
    node->left = insertTreeNode(node->left, s, ok);
  else if (cmp > 0)
    node->right = insertTreeNode(node->right, s, ok);
  else
    *ok = false;
  return node;
}

static TreeNode *findMinNode(TreeNode *node) {
  while (node && node->left)
    node = node->left;
  return node;
}

static TreeNode *removeTreeNode(TreeNode *node, const char *key, bool *ok) {
  if (!node)
    return NULL;
  int cmp = strcmp(key, node->data.lastName);
  if (cmp < 0) {
    node->left = removeTreeNode(node->left, key, ok);
  } else if (cmp > 0) {
    node->right = removeTreeNode(node->right, key, ok);
  } else {
    *ok = true;
    if (!node->left || !node->right) {
      TreeNode *temp = node->left ? node->left : node->right;
      free(node);
      return temp;
    }
    TreeNode *succ = findMinNode(node->right);
    node->data = succ->data;
    node->right = removeTreeNode(node->right, succ->data.lastName, ok);
  }
  return node;
}

static void inOrderNodes(const TreeNode *node, StudentList *list) {
  if (!node)
    return;
  inOrderNodes(node->left, list);
  studentListPush(list, &node->data);
  inOrderNodes(node->right, list);
}

static void searchByNodes(const TreeNode *node, StudentPredicate pred,
                          const void *ctx, StudentList *res) {
  if (!node)
    return;
  searchByNodes(node->left, pred, ctx, res);
  if (pred(&node->data, ctx))
    studentListPush(res, &node->data);
  searchByNodes(node->right, pred, ctx, res);
}

static int getHeightNodes(const TreeNode *node) {
  if (!node)
    return 0;
  int lh = getHeightNodes(node->left);
  int rh = getHeightNodes(node->right);
  return 1 + (lh > rh ? lh : rh);
}

static void printVisualNodes(const TreeNode *node, const char *prefix,
                             bool isLeft) {
  if (!node)
    return;
  printf("%s%s%s (%d, %d)\n", prefix, isLeft ? "|-- [L] " : "\\-- [R] ",
         node->data.lastName, node->data.admissionYear,
         node->data.specialtyCode);
  char nextPrefix[512];
  snprintf(nextPrefix, sizeof(nextPrefix), "%s%s", prefix,
           isLeft ? "|   " : "    ");
  printVisualNodes(node->left, nextPrefix, true);
  printVisualNodes(node->right, nextPrefix, false);
}

static void destroyTreeNodes(TreeNode *node) {
  if (!node)
    return;
  destroyTreeNodes(node->left);
  destroyTreeNodes(node->right);
  free(node);
}

static void bstInit(BinarySearchTree *tree) {
  tree->root = NULL;
  tree->count = 0;
}

static void bstClear(BinarySearchTree *tree) {
  destroyTreeNodes(tree->root);
  tree->root = NULL;
  tree->count = 0;
}

static bool bstInsert(BinarySearchTree *tree, const Student *s) {
  bool ok = false;
  tree->root = insertTreeNode(tree->root, s, &ok);
  if (ok)
    tree->count++;
  return ok;
}

static bool bstRemove(BinarySearchTree *tree, const char *key) {
  bool ok = false;
  tree->root = removeTreeNode(tree->root, key, &ok);
  if (ok)
    tree->count--;
  return ok;
}

static const Student *bstSearchByKey(const BinarySearchTree *tree,
                                     const char *key) {
  const TreeNode *cur = tree->root;
  while (cur) {
    int cmp = strcmp(key, cur->data.lastName);
    if (cmp == 0)
      return &cur->data;
    cur = (cmp < 0) ? cur->left : cur->right;
  }
  return NULL;
}

static void bstSearchBy(const BinarySearchTree *tree, StudentPredicate pred,
                        const void *ctx, StudentList *out) {
  searchByNodes(tree->root, pred, ctx, out);
}

static void bstGetInOrderList(const BinarySearchTree *tree, StudentList *out) {
  inOrderNodes(tree->root, out);
}

static int bstGetHeight(const BinarySearchTree *tree) {
  return getHeightNodes(tree->root);
}

static void bstPrintVisual(const BinarySearchTree *tree) {
  if (!tree->root) {
    printf("Дерево порожнє.\n");
    return;
  }
  printf("[Корінь] %s (%d, %d)\n", tree->root->data.lastName,
         tree->root->data.admissionYear, tree->root->data.specialtyCode);
  printVisualNodes(tree->root->left, "", true);
  printVisualNodes(tree->root->right, "", false);
}

typedef struct HashNode {
  Student data;
  struct HashNode *next;
} HashNode;

typedef struct {
  HashNode **buckets;
  size_t capacity;
  size_t count;
} HashTable;

static size_t htHashFunction(const char *key, size_t cap) {
  const uint64_t primeVal = 1000000000000037ULL;
  const uint64_t mult = 131ULL;
  uint64_t h = 0;
  for (const unsigned char *p = (const unsigned char *)key; *p; ++p)
    h = (h * mult + *p) % primeVal;
  return (size_t)(h % cap);
}

static void htInit(HashTable *ht, size_t initCap) {
  ht->capacity = initCap > 0 ? initCap : 31;
  ht->count = 0;
  ht->buckets = (HashNode **)calloc(ht->capacity, sizeof(HashNode *));
  if (!ht->buckets) {
    fprintf(stderr, "Memory allocation error\n");
    exit(EXIT_FAILURE);
  }
}

static void htClear(HashTable *ht) {
  for (size_t i = 0; i < ht->capacity; ++i) {
    HashNode *head = ht->buckets[i];
    while (head) {
      HashNode *tmp = head;
      head = head->next;
      free(tmp);
    }
    ht->buckets[i] = NULL;
  }
  ht->count = 0;
}

static void htFree(HashTable *ht) {
  htClear(ht);
  free(ht->buckets);
  ht->buckets = NULL;
  ht->capacity = 0;
}

static void htRehash(HashTable *ht, size_t newCap) {
  HashNode **newBuckets = (HashNode **)calloc(newCap, sizeof(HashNode *));
  if (!newBuckets) {
    fprintf(stderr, "Memory allocation error\n");
    exit(EXIT_FAILURE);
  }
  for (size_t i = 0; i < ht->capacity; ++i) {
    HashNode *curr = ht->buckets[i];
    while (curr) {
      HashNode *nxt = curr->next;
      size_t idx = htHashFunction(curr->data.lastName, newCap);
      curr->next = newBuckets[idx];
      newBuckets[idx] = curr;
      curr = nxt;
    }
  }
  free(ht->buckets);
  ht->buckets = newBuckets;
  ht->capacity = newCap;
}

static const Student *htSearchByKey(const HashTable *ht, const char *key) {
  size_t idx = htHashFunction(key, ht->capacity);
  for (const HashNode *cur = ht->buckets[idx]; cur; cur = cur->next) {
    if (strcmp(cur->data.lastName, key) == 0)
      return &cur->data;
  }
  return NULL;
}

static bool htInsert(HashTable *ht, const Student *s) {
  if (htSearchByKey(ht, s->lastName))
    return false;
  if ((double)(ht->count + 1) / (double)ht->capacity > 0.75)
    htRehash(ht, ht->capacity * 2 + 1);
  size_t idx = htHashFunction(s->lastName, ht->capacity);
  HashNode *node = (HashNode *)malloc(sizeof(HashNode));
  if (!node) {
    fprintf(stderr, "Memory allocation error\n");
    exit(EXIT_FAILURE);
  }
  node->data = *s;
  node->next = ht->buckets[idx];
  ht->buckets[idx] = node;
  ht->count++;
  return true;
}

static bool htRemove(HashTable *ht, const char *key) {
  size_t idx = htHashFunction(key, ht->capacity);
  HashNode *curr = ht->buckets[idx];
  HashNode *prev = NULL;
  while (curr) {
    if (strcmp(curr->data.lastName, key) == 0) {
      if (!prev)
        ht->buckets[idx] = curr->next;
      else
        prev->next = curr->next;
      free(curr);
      ht->count--;
      return true;
    }
    prev = curr;
    curr = curr->next;
  }
  return false;
}

static void htSearchBy(const HashTable *ht, StudentPredicate pred,
                       const void *ctx, StudentList *out) {
  for (size_t i = 0; i < ht->capacity; ++i) {
    for (const HashNode *cur = ht->buckets[i]; cur; cur = cur->next) {
      if (pred(&cur->data, ctx))
        studentListPush(out, &cur->data);
    }
  }
}

static double htGetLoadFactor(const HashTable *ht) {
  return ht->capacity ? (double)ht->count / (double)ht->capacity : 0.0;
}

static size_t htGetCollisionCount(const HashTable *ht) {
  size_t col = 0;
  for (size_t i = 0; i < ht->capacity; ++i) {
    size_t len = 0;
    for (const HashNode *cur = ht->buckets[i]; cur; cur = cur->next)
      len++;
    if (len > 1)
      col += (len - 1);
  }
  return col;
}

static size_t htGetMaxChainLength(const HashTable *ht) {
  size_t maxLen = 0;
  for (size_t i = 0; i < ht->capacity; ++i) {
    size_t len = 0;
    for (const HashNode *cur = ht->buckets[i]; cur; cur = cur->next)
      len++;
    if (len > maxLen)
      maxLen = len;
  }
  return maxLen;
}

static void htPrintTable(const HashTable *ht) {
  printf("\n================================ ХЕШ-ТАБЛИЦЯ "
         "================================\n"
         "Місткість: %zu | Кількість: %zu | Load Factor: %.3f | Колізій: %zu | "
         "Макс. ланцюжок: %zu\n"
         "--------------------------------------------------------------------"
         "--------\n",
         ht->capacity, ht->count, htGetLoadFactor(ht), htGetCollisionCount(ht),
         htGetMaxChainLength(ht));
  size_t shown = 0;
  for (size_t i = 0; i < ht->capacity; ++i) {
    if (ht->buckets[i]) {
      printf("[%4zu]: ", i);
      for (const HashNode *cur = ht->buckets[i]; cur; cur = cur->next) {
        printf("%s (%d, %d)", cur->data.lastName, cur->data.admissionYear,
               cur->data.specialtyCode);
        if (cur->next)
          printf(" -> ");
      }
      printf("\n");
      if (++shown >= 40 && ht->count > 50) {
        printf("... (показано перші 40 непорожніх бакетів)\n");
        break;
      }
    }
  }
  printf("===================================================================="
         "========\n");
}

static size_t utf8Length(const char *s) {
  size_t len = 0;
  for (const unsigned char *c = (const unsigned char *)s; *c; ++c) {
    if ((*c & 0xC0) != 0x80)
      ++len;
  }
  return len;
}

static void printStudentTable(const StudentList *list, const char *title) {
  printf("\n%s (знайдено: %zu)\n", title, list->size);
  if (list->size == 0) {
    printf("  [Немає записів]\n");
    return;
  }
  printf("+-----+----------------------------+------------+------------------"
         "--+\n"
         "|  #  | Прізвище (Ключове поле)    | Рік вступу | Шифр "
         "спеціальності |\n"
         "+-----+----------------------------+------------+------------------"
         "--+\n");
  for (size_t i = 0; i < list->size; ++i) {
    const Student *s = &list->items[i];
    size_t vLen = utf8Length(s->lastName);
    printf("| %3zu | %s", i + 1, s->lastName);
    for (size_t p = vLen; p < 27; ++p)
      putchar(' ');
    printf("| %10d | %18d |\n", s->admissionYear, s->specialtyCode);
  }
  printf("+-----+----------------------------+------------+------------------"
         "--+\n");
}

static int readInt(const char *prompt, int minVal, int maxVal) {
  int val = 0;
  printf("%s", prompt);
  while (true) {
    int rc = scanf("%d", &val);
    if (rc == 1 && val >= minVal && val <= maxVal)
      return val;
    if (rc == EOF)
      return minVal;
    if (rc != 1) {
      char bad[64];
      if (scanf("%63s", bad) == EOF)
        return minVal;
    }
    printf("Некоректне значення! Введіть число від %d до %d: ", minVal, maxVal);
  }
}

static double getNowNs(void) {
#ifdef _WIN32
  LARGE_INTEGER freq, counter;
  QueryPerformanceFrequency(&freq);
  QueryPerformanceCounter(&counter);
  return (double)counter.QuadPart * 1e9 / (double)freq.QuadPart;
#else
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
#endif
}

static bool matchAdmissionYear(const Student *s, const void *ctx) {
  return s->admissionYear == *(const int *)ctx;
}

static bool matchSpecialtyCode(const Student *s, const void *ctx) {
  return s->specialtyCode == *(const int *)ctx;
}

static void loadInitialDemoStudents(BinarySearchTree *tree, HashTable *table) {
  static const Student demo[] = {
      {"Шевченко", 2022, 121},   {"Коваленко", 2023, 122},
      {"Бондаренко", 2021, 121}, {"Бойко", 2024, 126},
      {"Ткаченко", 2022, 123},   {"Кравченко", 2023, 121},
      {"Ковальчук", 2021, 122},  {"Олійник", 2025, 126},
      {"Поліщук", 2022, 123},    {"Лисенко", 2024, 121},
      {"Савченко", 2023, 122},   {"Мельник", 2021, 126}};
  size_t count = sizeof(demo) / sizeof(demo[0]);
  for (size_t i = 0; i < count; ++i) {
    bstInsert(tree, &demo[i]);
    htInsert(table, &demo[i]);
  }
}

static uint64_t nextRng(uint64_t *state) {
  uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

static void generateBenchmarkDataset(size_t n, uint64_t *rng,
                                     StudentList *out) {
  static const char *prefixes[] = {
      "Коваль", "Шевч",  "Бондар", "Мельн",  "Ткач",   "Кравч",
      "Олійн",  "Поліщ", "Лисен",  "Савч",   "Руден",  "Мороз",
      "Козак",  "Павл",  "Семен",  "Климен", "Василь", "Григор"};
  static const char *suffixes[] = {
      "енко", "чук", "ик", "ський", "ов", "як", "евич", "ар", "ець", "ук"};
  static const int specialties[] = {121, 122, 123, 124, 125, 126};

  const size_t pCount = sizeof(prefixes) / sizeof(prefixes[0]);
  const size_t sCount = sizeof(suffixes) / sizeof(suffixes[0]);
  const size_t spCount = sizeof(specialties) / sizeof(specialties[0]);

  studentListReserve(out, n);
  for (size_t i = 0; i < n; ++i) {
    const char *pref = prefixes[nextRng(rng) % pCount];
    const char *suff = suffixes[nextRng(rng) % sCount];
    int year = 2020 + (int)(nextRng(rng) % 7);
    int spec = specialties[nextRng(rng) % spCount];
    Student st;
    snprintf(st.lastName, sizeof(st.lastName), "%s%s_%zu", pref, suff, i + 1);
    st.admissionYear = year;
    st.specialtyCode = spec;
    studentListPush(out, &st);
  }
}

typedef struct {
  size_t n;
  int treeH;
  double tInsertMs;
  double hInsertMs;
  double tKeyNs;
  double tNonKeyUs;
  double hKeyNs;
  double hNonKeyUs;
  size_t hCol;
  size_t hChain;
} BenchmarkRow;

static void runExperimentBenchmarks(void) {
  printf("\n==================================================================="
         "=====================\n"
         "            ЕКСПЕРИМЕНТАЛЬНЕ ДОСЛІДЖЕННЯ ТА ПОРІВНЯННЯ ЕФЕКТИВНОСТІ"
         "                    \n"
         "         (БІНАРНЕ ДЕРЕВО ПОШУКУ [BST] VS ХЕШ-ТАБЛИЦЯ, КЛЮЧ VS "
         "НЕКЛЮЧ)                 \n"
         "===================================================================="
         "====================\n");

  static const size_t testSizes[] = {1000, 5000, 10000, 25000, 50000};
  const size_t numTests = sizeof(testSizes) / sizeof(testSizes[0]);
  BenchmarkRow rows[5];
  uint64_t rng = 1337ULL;

  for (size_t idx = 0; idx < numTests; ++idx) {
    size_t n = testSizes[idx];
    printf("Тестування на обсязі N = %zu елементів...\n", n);

    StudentList dataset;
    studentListInit(&dataset);
    generateBenchmarkDataset(n, &rng, &dataset);

    BinarySearchTree bst;
    bstInit(&bst);
    HashTable ht;
    htInit(&ht, (size_t)((double)n * 1.3));

    double t0 = getNowNs();
    for (size_t i = 0; i < dataset.size; ++i)
      bstInsert(&bst, &dataset.items[i]);
    double tInsertMs = (getNowNs() - t0) / 1e6;

    t0 = getNowNs();
    for (size_t i = 0; i < dataset.size; ++i)
      htInsert(&ht, &dataset.items[i]);
    double hInsertMs = (getNowNs() - t0) / 1e6;

    const size_t qKeyCount = 10000;
    char (*keys)[64] = (char (*)[64])malloc(qKeyCount * 64);
    if (!keys) {
      fprintf(stderr, "Memory allocation error\n");
      exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < qKeyCount; ++i) {
      if (i % 5 == 0)
        snprintf(keys[i], 64, "AbsentKey_%zu", i);
      else
        snprintf(keys[i], 64, "%s", dataset.items[nextRng(&rng) % n].lastName);
    }

    volatile size_t found = 0;
    t0 = getNowNs();
    for (size_t i = 0; i < qKeyCount; ++i) {
      if (bstSearchByKey(&bst, keys[i]))
        found++;
    }
    double tKeyNs = (getNowNs() - t0) / (double)qKeyCount;

    found = 0;
    t0 = getNowNs();
    for (size_t i = 0; i < qKeyCount; ++i) {
      if (htSearchByKey(&ht, keys[i]))
        found++;
    }
    double hKeyNs = (getNowNs() - t0) / (double)qKeyCount;

    const size_t qNonCount = 50;
    static const int years[] = {2019, 2020, 2021, 2022, 2023, 2024, 2025, 2026};
    const size_t yCount = sizeof(years) / sizeof(years[0]);

    StudentList tmpRes;
    studentListInit(&tmpRes);

    t0 = getNowNs();
    for (size_t i = 0; i < qNonCount; ++i) {
      int y = years[i % yCount];
      tmpRes.size = 0;
      bstSearchBy(&bst, matchAdmissionYear, &y, &tmpRes);
      found += tmpRes.size;
    }
    double tNonKeyUs = ((getNowNs() - t0) / 1e3) / (double)qNonCount;

    t0 = getNowNs();
    for (size_t i = 0; i < qNonCount; ++i) {
      int y = years[i % yCount];
      tmpRes.size = 0;
      htSearchBy(&ht, matchAdmissionYear, &y, &tmpRes);
      found += tmpRes.size;
    }
    double hNonKeyUs = ((getNowNs() - t0) / 1e3) / (double)qNonCount;

    rows[idx].n = n;
    rows[idx].treeH = bstGetHeight(&bst);
    rows[idx].tInsertMs = tInsertMs;
    rows[idx].hInsertMs = hInsertMs;
    rows[idx].tKeyNs = tKeyNs;
    rows[idx].tNonKeyUs = tNonKeyUs;
    rows[idx].hKeyNs = hKeyNs;
    rows[idx].hNonKeyUs = hNonKeyUs;
    rows[idx].hCol = htGetCollisionCount(&ht);
    rows[idx].hChain = htGetMaxChainLength(&ht);

    studentListFree(&tmpRes);
    free(keys);
    bstClear(&bst);
    htFree(&ht);
    studentListFree(&dataset);
  }

  printf("\nТаблиця 1: Оцінка часу пошуку в Бінарному Дереві (Ключ vs "
         "Неключ)\n"
         "+-------+-----------+----------------------+------------------------+"
         "---------------------+\n"
         "|   N   | Висота h  | Пошук за Ключем (нс) | Пошук Неключове (мкс)  |"
         " Прискорення Ключ/Нк |\n"
         "+-------+-----------+----------------------+------------------------+"
         "---------------------+\n");
  for (size_t i = 0; i < numTests; ++i) {
    double denom = rows[i].tKeyNs > 0.001 ? rows[i].tKeyNs : 0.001;
    double ratio = (rows[i].tNonKeyUs * 1000.0) / denom;
    printf("| %5zu | %9d | %20.2f | %22.2f | %17.1fx |\n", rows[i].n,
           rows[i].treeH, rows[i].tKeyNs, rows[i].tNonKeyUs, ratio);
  }
  printf("+-------+-----------+----------------------+------------------------+"
         "---------------------+\n");

  printf("\nТаблиця 2: Порівняння пошуку за Ключем: Бінарне Дерево vs "
         "Хеш-Таблиця\n"
         "+-------+----------------------+----------------------+--------------"
         "-------+--------------------+\n"
         "|   N   | Дерево O(log N) (нс) | Хеш-таблиця O(1) (нс)| Різниця "
         "(Tree/Hash) | Колізій / Макс.лан |\n"
         "+-------+----------------------+----------------------+--------------"
         "-------+--------------------+\n");
  for (size_t i = 0; i < numTests; ++i) {
    double denom = rows[i].hKeyNs > 0.001 ? rows[i].hKeyNs : 0.001;
    double speedup = rows[i].tKeyNs / denom;
    char chainInfo[64];
    snprintf(chainInfo, sizeof(chainInfo), "%zu / %zu", rows[i].hCol,
             rows[i].hChain);
    printf("| %5zu | %20.2f | %20.2f | %17.2fx | %18s |\n", rows[i].n,
           rows[i].tKeyNs, rows[i].hKeyNs, speedup, chainInfo);
  }
  printf("+-------+----------------------+----------------------+--------------"
         "-------+--------------------+\n");

  printf("\nТаблиця 3: Час вставки та повного неключового пошуку O(N)\n"
         "+-------+--------------------+---------------------+----------------"
         "------+----------------------+\n"
         "|   N   | Вставка Дерево(мс) | Вставка ХешТабл(мс) | Неключ Дерево "
         "(мкс)  | Неключ ХешТабл (мкс) |\n"
         "+-------+--------------------+---------------------+----------------"
         "------+----------------------+\n");
  for (size_t i = 0; i < numTests; ++i) {
    printf("| %5zu | %18.3f | %19.3f | %20.2f | %20.2f |\n", rows[i].n,
           rows[i].tInsertMs, rows[i].hInsertMs, rows[i].tNonKeyUs,
           rows[i].hNonKeyUs);
  }
  printf("+-------+--------------------+---------------------+----------------"
         "------+----------------------+\n");
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
  SetConsoleCP(65001);
  SetConsoleOutputCP(65001);
#endif

  if (argc > 1 && strcmp(argv[1], "--benchmark") == 0) {
    runExperimentBenchmarks();
    return 0;
  }

  BinarySearchTree tree;
  bstInit(&tree);
  HashTable table;
  htInit(&table, 31);
  loadInitialDemoStudents(&tree, &table);

  int choice = -1;
  while (choice != 0) {
    printf(
        "\n==================================================================="
        "=\n"
        "    ЛАБОРАТОРНА РОБОТА 6    \n"
        "====================================================================\n"
        "  1. Додати нового студента (в Дерево та Хеш-таблицю)\n"
        "  2. Видалити студента за прізвищем (ключем)\n"
        "  3. Знайти студента за прізвищем (ключовий пошук)\n"
        "  4. Знайти студентів за роком вступу (неключовий пошук)\n"
        "  5. Знайти студентів за шифром спеціальності (неключовий пошук)\n"
        "  6. Вивести бінарне дерево (LNR відсортований список та ієрархія)\n"
        "  7. Вивести хеш-таблицю (бакети, ланцюжки та колізії)\n"
        "  8. Скинути та завантажити тестові демонстраційні дані (12 записів)\n"
        "  9. Запустити експериментальний бенчмарк (N до 50 000)\n"
        " 10. Очистити всі структури\n"
        "  0. Вихід з програми\n"
        "--------------------------------------------------------------------\n");

    choice = readInt("Ваш вибір: ", 0, 10);

    switch (choice) {
    case 1: {
      char name[64];
      printf("Введіть прізвище студента (унікальний ключ): ");
      if (scanf("%63s", name) != 1)
        break;
      int year = readInt("Введіть рік вступу (2020..2026): ", 2020, 2026);
      int spec =
          readInt("Введіть шифр спеціальності (додатне число): ", 1, 9999);
      Student s = makeStudent(name, year, spec);
      if (bstInsert(&tree, &s) && htInsert(&table, &s)) {
        printf("[УСПІХ]: Студента %s успішно додано в обидві структури!\n",
               name);
      } else {
        printf("[ПОМИЛКА]: Студент з прізвищем '%s' вже існує в системі!\n",
               name);
      }
      break;
    }
    case 2: {
      char name[64];
      printf("Введіть прізвище студента для вилучення: ");
      if (scanf("%63s", name) != 1)
        break;
      if (bstRemove(&tree, name) && htRemove(&table, name)) {
        printf("[УСПІХ]: Студента '%s' успішно видалено з Дерева та "
               "Хеш-таблиці.\n",
               name);
      } else {
        printf("[НЕ ЗНАЙДЕНО]: Студента з прізвищем '%s' немає в структурах.\n",
               name);
      }
      break;
    }
    case 3: {
      char name[64];
      printf("Введіть прізвище для пошуку: ");
      if (scanf("%63s", name) != 1)
        break;
      const Student *fromTree = NULL;
      const Student *fromTable = NULL;
      double t0 = getNowNs();
      fromTree = bstSearchByKey(&tree, name);
      double treeNs = getNowNs() - t0;

      t0 = getNowNs();
      fromTable = htSearchByKey(&table, name);
      double tableNs = getNowNs() - t0;

      if (fromTree && fromTable) {
        printf("\n[РЕЗУЛЬТАТ ПОШУКУ ЗА КЛЮЧЕМ]:\n"
               "  Прізвище:           %s\n"
               "  Рік вступу:         %d\n"
               "  Шифр спеціальності: %d\n"
               "--------------------------------------------------------\n"
               "  Час пошуку в Дереві (BST):   %.1f нс\n"
               "  Час пошуку в Хеш-таблиці:    %.1f нс\n",
               fromTree->lastName, fromTree->admissionYear,
               fromTree->specialtyCode, treeNs, tableNs);
      } else {
        printf("[НЕ ЗНАЙДЕНО]: Студента з таким прізвищем немає.\n");
      }
      break;
    }
    case 4: {
      int year =
          readInt("Введіть рік вступу для пошуку (2020..2026): ", 2020, 2026);
      StudentList res;
      studentListInit(&res);
      double t0 = getNowNs();
      bstSearchBy(&tree, matchAdmissionYear, &year, &res);
      double durUs = (getNowNs() - t0) / 1e3;
      char title[96];
      snprintf(title, sizeof(title), "Студенти за роком вступу %d", year);
      printStudentTable(&res, title);
      printf("Час неключового пошуку в повному дереві: %.2f мкс\n", durUs);
      studentListFree(&res);
      break;
    }
    case 5: {
      int spec = readInt("Введіть шифр спеціальності для пошуку: ", 1, 9999);
      StudentList res;
      studentListInit(&res);
      double t0 = getNowNs();
      bstSearchBy(&tree, matchSpecialtyCode, &spec, &res);
      double durUs = (getNowNs() - t0) / 1e3;
      char title[96];
      snprintf(title, sizeof(title), "Студенти за шифром спеціальності %d",
               spec);
      printStudentTable(&res, title);
      printf("Час неключового пошуку в повному дереві: %.2f мкс\n", durUs);
      studentListFree(&res);
      break;
    }
    case 6: {
      printf("\n1. Впорядкований список студентів (In-Order Traversal LNR):\n");
      StudentList inOrder;
      studentListInit(&inOrder);
      bstGetInOrderList(&tree, &inOrder);
      printStudentTable(&inOrder,
                        "Впорядкований список за алфавітом (Дерево)");
      studentListFree(&inOrder);
      printf("Загальна кількість вузлів: %zu | Висота дерева: %d\n"
             "\n2. Ієрархічна структура бінарного дерева:\n",
             tree.count, bstGetHeight(&tree));
      bstPrintVisual(&tree);
      break;
    }
    case 7: {
      htPrintTable(&table);
      break;
    }
    case 8: {
      bstClear(&tree);
      htClear(&table);
      loadInitialDemoStudents(&tree, &table);
      printf("[УСПІХ]: 12 тестових студентів завантажено в обидві структури!\n");
      break;
    }
    case 9: {
      runExperimentBenchmarks();
      break;
    }
    case 10: {
      bstClear(&tree);
      htClear(&table);
      printf("[УСПІХ]: Всі структури очищено.\n");
      break;
    }
    case 0: {
      printf("Роботу завершено. Успішного захисту лабораторної роботи!\n");
      break;
    }
    }
  }

  bstClear(&tree);
  htFree(&table);
  return 0;
}

