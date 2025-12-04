#define _CRT_SECURE_NO_WARNINGS 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 상수 정의
#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200
#define FILENAME "dataset_id_ascending.csv"

// 데이터 구조
typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
} Student;

// AVL 노드 구조
typedef struct AVLNode {
    Student data;
    struct AVLNode* left;
    struct AVLNode* right;
    int height;
} AVLNode;

// 비교 횟수 전역 변수
long long comparison_count = 0;

// ------------------------------------------------------------------
// 헬퍼 함수
// ------------------------------------------------------------------
int get_max(int a, int b) {
    return (a > b) ? a : b;
}

int get_height(AVLNode* node) {
    return node ? node->height : 0;
}

int get_balance(AVLNode* node) {
    return node ? get_height(node->left) - get_height(node->right) : 0;
}

AVLNode* create_node(Student s) {
    AVLNode* node = (AVLNode*)malloc(sizeof(AVLNode));
    if (!node) {
        perror("노드 생성 실패");
        exit(1);
    }
    node->data = s;
    node->left = node->right = NULL;
    node->height = 1;
    return node;
}

// qsort 비교 함수 (ID 기준)
int compare_students(const void* a, const void* b) {
    Student* s1 = (Student*)a;
    Student* s2 = (Student*)b;
    return s1->id - s2->id;
}


// ------------------------------------------------------------------
// 파일 입출력 함수
// ------------------------------------------------------------------

// 파일에서 Student 데이터를 로드 (동적 배열 사용)
Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        perror("파일 열기 실패");
        *out_count = 0;
        return NULL;
    }

    char line[MAX_LINE_LEN];
    int capacity = 100; // 초기 용량 100으로 설정
    int count = 0;
    Student* arr = (Student*)malloc(sizeof(Student) * capacity);

    if (!arr) {
        perror("초기 메모리 할당 실패");
        fclose(fp);
        *out_count = 0;
        return NULL;
    }

    // 헤더(첫 줄) 건너뛰기
    if (!fgets(line, sizeof(line), fp)) {
        free(arr);
        fclose(fp);
        *out_count = 0;
        return NULL;
    }

    while (fgets(line, sizeof(line), fp)) {
        // 동적 배열 크기 조정
        if (count >= capacity) {
            capacity *= 2;
            Student* temp = (Student*)realloc(arr, sizeof(Student) * capacity);
            if (!temp) {
                perror("메모리 재할당 실패");
                free(arr);
                fclose(fp);
                *out_count = 0;
                return NULL;
            }
            arr = temp;
        }

        // CSV 토큰 분리 및 데이터 파싱
        Student s = { 0 };
        char* token = strtok(line, ",");
        if (!token) continue;
        s.id = atoi(token);

        token = strtok(NULL, ",");
        if (token) strncpy(s.name, token, MAX_NAME_LEN - 1);
        s.name[MAX_NAME_LEN - 1] = '\0';

        token = strtok(NULL, ",");
        s.gender = token && token[0] ? token[0] : 'U';

        token = strtok(NULL, ",");
        s.korean = token ? atoi(token) : 0;

        token = strtok(NULL, ",");
        s.english = token ? atoi(token) : 0;

        token = strtok(NULL, ",");
        s.math = token ? atoi(token) : 0;

        arr[count++] = s;
    }

    fclose(fp);
    *out_count = count;
    // 최종적으로 필요한 크기로 재할당
    Student* final_arr = (Student*)realloc(arr, sizeof(Student) * count);
    return final_arr ? final_arr : arr;
}


// ------------------------------------------------------------------
// 비정렬 배열 연산 (순차 탐색)
// ------------------------------------------------------------------

// 삽입: 배열 끝에 추가 (비교 횟수: 0)
void unsorted_insert(Student** arr, int* count, Student s) {
    Student* temp = (Student*)realloc(*arr, sizeof(Student) * (*count + 1));
    if (!temp) {
        perror("unsorted_insert 재할당 실패");
        return;
    }
    *arr = temp;
    (*arr)[*count] = s;
    (*count)++;
    comparison_count = 0; // 명시적으로 0으로 설정
}

// 검색: 순차 탐색 (비교 횟수 카운트)
int unsorted_search(Student* arr, int count, int id) {
    comparison_count = 0;
    for (int i = 0; i < count; i++) {
        comparison_count++; // 순차 탐색 비교
        if (arr[i].id == id) {
            return i;
        }
    }
    return -1;
}

// 삭제: 순차 탐색 후 (맨 뒤 데이터로 대체), 비교 횟수는 탐색 비용
void unsorted_delete(Student** arr, int* count, int id) {
    int idx = unsorted_search(*arr, *count, id); // 비교 횟수: comparison_count에 저장됨

    if (idx != -1) {
        // 삭제: 마지막 요소를 삭제 위치로 이동 (비교 횟수: 0)
        (*arr)[idx] = (*arr)[*count - 1];
        (*count)--;
        // 메모리 해제
        if (*count > 0) {
            Student* temp = (Student*)realloc(*arr, sizeof(Student) * (*count));
            if (temp) *arr = temp;
        }
        else {
            free(*arr);
            *arr = NULL;
        }
    }
}


// ------------------------------------------------------------------
// 정렬 배열 연산 (이진 탐색)
// ------------------------------------------------------------------

// 삽입: 정렬 위치 찾기 및 데이터 이동 (비교 횟수 카운트)
void sorted_insert(Student** arr, int* count, Student s) {
    comparison_count = 0; // 삽입 비교 횟수 측정 시작
    Student* temp = (Student*)realloc(*arr, sizeof(Student) * (*count + 1));
    if (!temp) {
        perror("sorted_insert 재할당 실패");
        return;
    }
    *arr = temp;

    int i = *count - 1;
    // 삽입 위치를 찾으면서 데이터를 뒤로 이동
    while (i >= 0) {
        comparison_count++; // 삽입 위치 비교
        if ((*arr)[i].id > s.id) {
            (*arr)[i + 1] = (*arr)[i]; // 데이터 이동
            i--;
        }
        else {
            break;
        }
    }
    (*arr)[i + 1] = s;
    (*count)++;
}

// 검색: 이진 탐색 (비교 횟수 카운트)
int sorted_binary_search(Student* arr, int count, int id) {
    int left = 0, right = count - 1;
    comparison_count = 0; // 이진 탐색 비교 횟수 측정 시작

    while (left <= right) {
        int mid = left + (right - left) / 2;

        comparison_count++; // ID 비교
        if (arr[mid].id == id) {
            return mid;
        }

        // 탐색 방향 결정
        if (arr[mid].id < id) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }
    return -1;
}

// 삭제: 이진 탐색 후 데이터 이동, 비교 횟수는 탐색 비용
void sorted_delete(Student** arr, int* count, int id) {
    int idx = sorted_binary_search(*arr, *count, id); // 비교 횟수: comparison_count에 저장됨

    if (idx != -1) {
        // 삭제: 데이터 이동 (비교 횟수: 0)
        for (int i = idx; i < *count - 1; i++) {
            (*arr)[i] = (*arr)[i + 1];
        }
        (*count)--;
        // 메모리 해제
        if (*count > 0) {
            Student* temp = (Student*)realloc(*arr, sizeof(Student) * (*count));
            if (temp) *arr = temp;
        }
        else {
            free(*arr);
            *arr = NULL;
        }
    }
}


// ------------------------------------------------------------------
// AVL Tree 연산
// ------------------------------------------------------------------

// AVL 회전 함수
AVLNode* rotate_right(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;
    x->right = y;
    y->left = T2;
    y->height = get_max(get_height(y->left), get_height(y->right)) + 1;
    x->height = get_max(get_height(x->left), get_height(x->right)) + 1;
    return x;
}

AVLNode* rotate_left(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;
    y->left = x;
    x->right = T2;
    x->height = get_max(get_height(x->left), get_height(x->right)) + 1;
    y->height = get_max(get_height(y->left), get_height(y->right)) + 1;
    return y;
}

// 삽입: AVL Tree (균형 유지 및 비교 횟수 카운트)
AVLNode* avl_insert(AVLNode* node, Student s) {
    if (!node) return create_node(s);

    // 1. 일반 BST 삽입 및 비교 횟수
    comparison_count++; // ID 비교
    if (s.id < node->data.id) {
        node->left = avl_insert(node->left, s);
    }
    else if (s.id > node->data.id) {
        node->right = avl_insert(node->right, s);
    }
    else
        return node; // 중복

    // 2. 높이 업데이트 및 균형 인수 계산
    node->height = 1 + get_max(get_height(node->left), get_height(node->right));
    int balance = get_balance(node);

    // 3. 불균형 해결 (4가지 경우) - 균형 인수 및 조건 비교 횟수 추가

    // LL
    comparison_count++; // balance > 1 체크
    if (balance > 1) {
        comparison_count++; // s.id < node->left->data.id 체크
        if (s.id < node->left->data.id) return rotate_right(node);
    }

    // RR
    comparison_count++; // balance < -1 체크
    if (balance < -1) {
        comparison_count++; // s.id > node->right->data.id 체크
        if (s.id > node->right->data.id) return rotate_left(node);
    }

    // LR
    comparison_count++; // balance > 1 체크
    if (balance > 1) {
        comparison_count++; // s.id > node->left->data.id 체크
        if (s.id > node->left->data.id) {
            node->left = rotate_left(node->left);
            return rotate_right(node);
        }
    }

    // RL
    comparison_count++; // balance < -1 체크
    if (balance < -1) {
        comparison_count++; // s.id < node->right->data.id 체크
        if (s.id < node->right->data.id) {
            node->right = rotate_right(node->right);
            return rotate_left(node);
        }
    }

    return node;
}

// 검색: AVL Tree (비교 횟수 카운트)
AVLNode* avl_search(AVLNode* node, int id) {
    comparison_count = 0; // 검색 비교 횟수 측정 시작
    while (node) {
        comparison_count++; // ID 비교
        if (id == node->data.id) return node;
        else if (id < node->data.id) node = node->left;
        else node = node->right;
    }
    return NULL;
}

AVLNode* min_value_node(AVLNode* node) {
    AVLNode* current = node;
    while (current->left) current = current->left;
    return current;
}

// 삭제: AVL Tree (균형 유지 및 비교 횟수 카운트)
AVLNode* avl_delete(AVLNode* root, int id) {
    if (!root) return root;

    // 1. 일반 BST 삭제 (탐색 과정에서 비교 횟수 카운트)
    comparison_count++;
    if (id < root->data.id) {
        root->left = avl_delete(root->left, id);
    }
    else if (id > root->data.id) {
        root->right = avl_delete(root->right, id);
    }
    else {
        // ID 일치 (삭제 노드)
        if ((!root->left) || (!root->right)) {
            AVLNode* temp = root->left ? root->left : root->right;
            if (!temp) { temp = root; root = NULL; }
            else { *root = *temp; }
            free(temp);
        }
        else {
            AVLNode* temp = min_value_node(root->right);
            root->data = temp->data;
            root->right = avl_delete(root->right, temp->data.id);
        }
    }

    if (!root) return root;

    // 2. 높이 업데이트 및 균형 인수 계산
    root->height = 1 + get_max(get_height(root->left), get_height(root->right));
    int balance = get_balance(root);

    // 3. 불균형 해결 (4가지 경우) - 비교 횟수 추가

    // LL/LR
    comparison_count++;
    if (balance > 1) {
        comparison_count++;
        if (get_balance(root->left) >= 0) // LL
            return rotate_right(root);
        else { // LR
            root->left = rotate_left(root->left);
            return rotate_right(root);
        }
    }

    // RR/RL
    comparison_count++;
    if (balance < -1) {
        comparison_count++;
        if (get_balance(root->right) <= 0) // RR
            return rotate_left(root);
        else { // RL
            root->right = rotate_right(root->right);
            return rotate_left(root);
        }
    }

    return root;
}

// 메모리 해제
void free_avl_tree(AVLNode* node) {
    if (node) {
        free_avl_tree(node->left);
        free_avl_tree(node->right);
        free(node);
    }
}


// ------------------------------------------------------------------
// 메인 테스트 함수
// ------------------------------------------------------------------

typedef struct {
    long long initial_insert;
    long long single_insert;
    long long search_found;
    long long delete_comp;
} TestResult;

int main(int argc, char* argv[]) {
    int count = 0;
    Student* original_data = load_students(FILENAME, &count);

    if (!original_data || count == 0) {
        fprintf(stderr, "데이터 로드 실패: %s 파일을 확인하세요.\n", FILENAME);
        return 1;
    }

    printf("=== 데이터 구조 성능 비교 분석 ===\n");
    printf("기준 파일: %s\n", FILENAME);
    printf("총 데이터 개수: %d\n\n", count);

    // 테스트용 ID 정의
    int search_id = original_data[count / 2].id; // 중간값 검색
    int delete_id = original_data[count / 4].id; // 1/4 지점 삭제
    Student new_student = original_data[count - 1]; // 새로운 삽입 데이터
    new_student.id = original_data[count - 1].id + 1; // 기존 ID와 겹치지 않는 새로운 ID

    TestResult results[3] = { 0 }; // 0: Unsorted, 1: Sorted, 2: AVL

    // ------------------------------------------------------------
    // [ 1. 비정렬 배열 테스트 ]
    // ------------------------------------------------------------
    printf("======================================\n");
    printf("[ 1. 비정렬 배열 (순차 탐색) ]\n");

    // 원본 데이터 복사 및 초기화
    Student* unsorted_arr = (Student*)malloc(sizeof(Student) * count);
    memcpy(unsorted_arr, original_data, sizeof(Student) * count);
    int unsorted_count = count;

    // 초기 삽입 (N개) - 맨 뒤 추가이므로 비교 횟수 0
    results[0].initial_insert = 0;

    // 추가 삽입 (1개) - 맨 뒤 추가이므로 비교 횟수 0
    unsorted_insert(&unsorted_arr, &unsorted_count, new_student);
    results[0].single_insert = comparison_count;

    // 검색 (O(N)) - 순차 탐색
    unsorted_search(unsorted_arr, unsorted_count, search_id);
    results[0].search_found = comparison_count;

    // 삭제 (O(N) - 탐색 비용) - 순차 탐색 후 삭제
    unsorted_delete(&unsorted_arr, &unsorted_count, delete_id);
    results[0].delete_comp = comparison_count;
    printf("  - 삭제 (ID=%d): 비교 횟수 = %lld (순차 탐색 비용)\n", delete_id, results[0].delete_comp);


    // ------------------------------------------------------------
    // [ 2. 정렬 배열 테스트 ]
    // ------------------------------------------------------------
    printf("======================================\n");
    printf("[ 2. 정렬 배열 (이진 탐색) ]\n");

    // 원본 데이터 복사
    Student* sorted_arr = (Student*)malloc(sizeof(Student) * count);
    memcpy(sorted_arr, original_data, sizeof(Student) * count);
    int sorted_count = 0; // 초기 카운트 0으로 설정하여 삽입 테스트

    // 초기 삽입 (N개) - 삽입 시마다 정렬 위치 탐색 및 데이터 이동 비용 누적
    long long total_initial_insert_comp = 0;
    for (int i = 0; i < count; i++) {
        // 삽입 전에 배열을 오름차순으로 정렬하는 것은 비효율적이므로, 
        // 초기 배열이 오름차순(파일 특성)임을 이용해 순서대로 삽입하여 최악의 삽입 비용을 측정.
        sorted_insert(&sorted_arr, &sorted_count, original_data[i]);
        total_initial_insert_comp += comparison_count;
    }
    results[1].initial_insert = total_initial_insert_comp;
    printf("  - 초기 삽입 (%d개): 총 비교 횟수 = %lld (데이터 이동에 필요한 비교 포함)\n", count, results[1].initial_insert);

    // 추가 삽입 (O(N) - 위치 찾기 및 이동)
    sorted_insert(&sorted_arr, &sorted_count, new_student);
    results[1].single_insert = comparison_count;
    printf("  - 추가 삽입 (ID=%d): 비교 횟수 = %lld\n", new_student.id, results[1].single_insert);

    // 검색 (O(log N)) - 이진 탐색
    sorted_binary_search(sorted_arr, sorted_count, search_id);
    results[1].search_found = comparison_count;
    printf("  - 검색 (ID=%d): 비교 횟수 = %lld (이진 탐색)\n", search_id, results[1].search_found);

    // 삭제 (O(log N) - 탐색 비용) - 이진 탐색 후 삭제
    sorted_delete(&sorted_arr, &sorted_count, delete_id);
    results[1].delete_comp = comparison_count;
    printf("  - 삭제 (ID=%d): 비교 횟수 = %lld (이진 탐색 비용)\n", delete_id, results[1].delete_comp);


    // ------------------------------------------------------------
    // [ 3. AVL Tree 테스트 ]
    // ------------------------------------------------------------
    printf("======================================\n");
    printf("[ 3. AVL Tree ]\n");
    AVLNode* avl_root = NULL;

    // 초기 삽입 (N개) - 균형 유지 비용 포함 (O(N log N))
    comparison_count = 0;
    for (int i = 0; i < count; i++) {
        avl_root = avl_insert(avl_root, original_data[i]);
    }
    results[2].initial_insert = comparison_count;
    printf("  - 초기 삽입 (%d개): 총 비교 횟수 = %lld (균형 유지 비용 포함)\n", count, results[2].initial_insert);

    // 추가 삽입 (O(log N))
    comparison_count = 0;
    avl_root = avl_insert(avl_root, new_student);
    results[2].single_insert = comparison_count;
    printf("  - 추가 삽입 (ID=%d): 비교 횟수 = %lld\n", new_student.id, results[2].single_insert);

    // 검색 (O(log N))
    avl_search(avl_root, search_id);
    results[2].search_found = comparison_count;
    printf("  - 검색 (ID=%d): 비교 횟수 = %lld\n", search_id, results[2].search_found);

    // 삭제 (O(log N) - 탐색 및 균형 유지)
    comparison_count = 0;
    avl_root = avl_delete(avl_root, delete_id);
    results[2].delete_comp = comparison_count;
    printf("  - 삭제 (ID=%d): 비교 횟수 = %lld (탐색 및 균형 유지 비용 포함)\n", delete_id, results[2].delete_comp);


    // ------------------------------------------------------------
    // [ 최종 결과 요약 ]
    // ------------------------------------------------------------
    printf("======================================\n");
    printf("\n\n=== 자료구조별 연산 비교 횟수 최종 요약 (N=%d) ===\n", count);
    printf("-------------------------------------------------------------------------------------------------------------------------------------\n");
    printf("| 자료구조            | 초기 삽입 (N개) | 추가 삽입 (1개) | 검색 (존재) | 삭제 (탐색 + 기타 비용) |\n");
    printf("-------------------------------------------------------------------------------------------------------------------------------------\n");
    printf("| 비정렬 배열 (순차)  | %13lld | %15lld | %11lld | %24lld (순차 탐색) |\n",
        results[0].initial_insert, results[0].single_insert, results[0].search_found, results[0].delete_comp);
    printf("| 정렬 배열 (이진)    | %13lld | %15lld | %11lld | %24lld (이진 탐색) |\n",
        results[1].initial_insert, results[1].single_insert, results[1].search_found, results[1].delete_comp);
    printf("| AVL Tree            | %13lld | %15lld | %11lld | %24lld (균형 유지) |\n",
        results[2].initial_insert, results[2].single_insert, results[2].search_found, results[2].delete_comp);
    printf("-------------------------------------------------------------------------------------------------------------------------------------\n");

    // 메모리 해제
    free(original_data);
    free(unsorted_arr);
    free(sorted_arr);
    free_avl_tree(avl_root);

    return 0;
}