#pragma once
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <algorithm>
#include <chrono>

using namespace std;
using namespace std::chrono;

/**
 * @class Sudoku
 * @brief كلاس لحل ومقارنة خوارزميات سودوكو المختلفة
 * 
 * يدعم هذا الكلاس ثلاث خوارزميات رئيسية:
 * 1. البحث بالعمق مع التراجع (DFS Backtracking)
 * 2. البحث المحسّن باستخدام MRV وLCV والتفحص المسبق
 * 3. خوارزمية Min-Conflicts
 */
class Sudoku {
private:
    int grid[9][9];        ///< مصفوفة اللوحة الحالية
    int original[9][9];    ///< نسخة احتياطية من اللوحة الأصلية للمقارنة

public:
    // إحصائيات الأداء لكل خوارزمية
    int stepsDFS = 0, backtracksDFS = 0;           ///< إحصائيات DFS العادي
    int stepsImproved = 0, backtracksImproved = 0; ///< إحصائيات DFS المحسّن
    int stepsMinConflicts = 0;                     ///< إحصائيات Min-Conflicts

    /**
     * @brief المُنشئ الافتراضي - يهيء اللوحة بأصفار
     */
    Sudoku() {
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                grid[r][c] = 0;
    }

    // ============================
    // وظائف العرض والواجهة
    // ============================

    /**
     * @brief يطبّق واجهة اللوحة في المخرجات
     * @details تنظف الشاشة وتعرض اللوحة بتنسيق مقروء
     */
    void printUI() const {
        #ifdef _WIN32
            system("cls");   // تنظيف الشاشة في ويندوز
        #else
            system("clear"); // تنظيف الشاشة في لينكس/ماك
        #endif
        
        cout << "\n=========== SUDOKU SOLVER ===========\n";
        cout << " Using DFS Backtracking (Basic & Improved) & Min-Conflicts\n";
        cout << "======================================\n\n";

        for (int r = 0; r < 9; r++) {
            if (r % 3 == 0)
                cout << "-----------------------------------------\n";
            for (int c = 0; c < 9; c++) {
                if (c % 3 == 0) cout << "| ";
                if (grid[r][c] == 0) cout << ". ";
                else cout << grid[r][c] << " ";
            }
            cout << "|\n";
        }
        cout << "-----------------------------------------\n\n";
    }

    /**
     * @brief يقرأ اللوحة من المستخدم
     * @details يأخذ 81 رقم من المستخدم (0 للخانة الفارغة)
     */
    void readFromUser() {
        cout << "أدخل لوحة سودوكو (0 = خانة فارغة):\n";
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                cin >> grid[r][c];
    }

    // ============================
    // وظائف فحص القواعد
    // ============================

    /**
     * @brief يتحقق من وجود القيمة في الصف
     * @param row رقم الصف (0-8)
     * @param val القيمة المراد فحصها (1-9)
     * @return true إذا كانت القيمة غير موجودة في الصف
     */
    bool checkRow(int row, int val) const {
        for (int c = 0; c < 9; c++)
            if (grid[row][c] == val) return false;
        return true;
    }

    /**
     * @brief يتحقق من وجود القيمة في العمود
     * @param col رقم العمود (0-8)
     * @param val القيمة المراد فحصها (1-9)
     * @return true إذا كانت القيمة غير موجودة في العمود
     */
    bool checkCol(int col, int val) const {
        for (int r = 0; r < 9; r++)
            if (grid[r][col] == val) return false;
        return true;
    }

    /**
     * @brief يتحقق من وجود القيمة في المربع 3x3
     * @param row رقم صف الخانة
     * @param col رقم عمود الخانة
     * @param val القيمة المراد فحصها (1-9)
     * @return true إذا كانت القيمة غير موجودة في المربع
     */
    bool checkBox(int row, int col, int val) const {
        int sr = (row / 3) * 3; // صف بداية المربع
        int sc = (col / 3) * 3; // عمود بداية المربع
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                if (grid[sr + r][sc + c] == val) return false;
        return true;
    }

    /**
     * @brief يتحقق من إمكانية وضع القيمة في الخانة
     * @param row رقم الصف
     * @param col رقم العمود
     * @param val القيمة المراد وضعها
     * @return true إذا كانت القيمة آمنة في الخانة
     */
    bool isSafe(int row, int col, int val) const {
        return checkRow(row, val) && checkCol(col, val) && checkBox(row, col, val);
    }

    // ============================
    // وظائف البحث عن الخانات الفارغة
    // ============================

    /**
     * @brief يبحث عن أول خانة فارغة في اللوحة
     * @param row [out] سيتم تخزين رقم الصف هنا
     * @param col [out] سيتم تخزين رقم العمود هنا
     * @return true إذا وجد خانة فارغة
     */
    bool findEmpty(int &row, int &col) const {
        for (row = 0; row < 9; row++)
            for (col = 0; col < 9; col++)
                if (grid[row][col] == 0) return true;
        return false;
    }

    // ============================
    // DFS Backtracking العادي
    // ============================

    /**
     * @brief يحل اللوحة باستخدام DFS مع إحصائيات
     * @details يستخدم البحث بالعمق مع التراجع بشكل تقليدي
     * @return true إذا تم حل اللوحة
     */
    bool solveWithStats() {
        int row, col;
        if (!findEmpty(row, col)) return true; // تم حل اللوحة

        // جرب الأرقام من 1 إلى 9
        for (int num = 1; num <= 9; num++) {
            stepsDFS++;
            if (isSafe(row, col, num)) {
                grid[row][col] = num;
                if (solveWithStats()) return true;
                grid[row][col] = 0; // تراجع
                backtracksDFS++;
            }
        }
        return false;
    }

    // ============================
    // DFS المحسّن (MRV + LCV + Forward Checking)
    // ============================

    /**
     * @brief يرجع قائمة بالقيم الممكنة لخانة معينة
     * @param row رقم الصف
     * @param col رقم العمود
     * @return قائمة بالأرقام الممكنة
     */
    vector<int> getPossibleValues(int row, int col) const {
        vector<int> vals;
        if (grid[row][col] != 0) return vals; // الخانة مملوءة مسبقاً
        
        for (int i = 1; i <= 9; i++)
            if (isSafe(row, col, i))
                vals.push_back(i);
        return vals;
    }

    /**
     * @brief يجد الخانة بأقل عدد من القيم الممكنة (MRV)
     * @param row [out] سيتم تخزين رقم الصف هنا
     * @param col [out] سيتم تخزين رقم العمود هنا
     * @return true إذا وجد خانة فارغة
     */
    bool findMRVCell(int &row, int &col) const {
        int minCount = 10; // قيمة أكبر من 9
        bool found = false;
        
        for (int r = 0; r < 9; r++) {
            for (int c = 0; c < 9; c++) {
                if (grid[r][c] == 0) {
                    int size = getPossibleValues(r, c).size();
                    if (size == 0) return false; // فرع غير صالح
                    
                    if (size < minCount) {
                        minCount = size;
                        row = r;
                        col = c;
                        found = true;
                    }
                }
            }
        }
        return found;
    }

    /**
     * @brief يرجع قائمة القيم مرتبة حسب أقل قيمة مؤثرة (LCV)
     * @param row رقم الصف
     * @param col رقم العمود
     * @return قائمة بالقيم مرتبة تصاعدياً حسب تأثيرها
     */
    vector<int> getLCVOrder(int row, int col) const {
        vector<int> vals = getPossibleValues(row, col);
        
        // قم بترتيب القيم حسب عدد الخانات التي تؤثر عليها (أقل تأثير أولاً)
        sort(vals.begin(), vals.end(), [&](int a, int b) {
            int countA = 0, countB = 0;
            for (int r = 0; r < 9; r++)
                for (int c = 0; c < 9; c++)
                    if (grid[r][c] == 0) {
                        if (isSafe(r, c, a)) countA++;
                        if (isSafe(r, c, b)) countB++;
                    }
            return countA > countB; // قيم أكثر تأثيراً تأتي أولاً
        });
        return vals;
    }

    /**
     * @brief يقوم بالتفحص المسبق للتحقق من وجود خانات بدون قيم ممكنة
     * @return true إذا كان كل خانة فارغة لديها على الأقل قيمة واحدة ممكنة
     */
    bool forwardCheck() const {
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                if (grid[r][c] == 0 && getPossibleValues(r, c).empty())
                    return false;
        return true;
    }

    /**
     * @brief يحل اللوحة باستخدام الخوارزمية المحسنة مع إحصائيات
     * @return true إذا تم حل اللوحة
     */
    bool solveImprovedWithStats() {
        int row, col;
        if (!findMRVCell(row, col)) return true; // تم حل اللوحة
        
        // جرب القيم مرتبة حسب LCV
        for (int num : getLCVOrder(row, col)) {
            stepsImproved++;
            grid[row][col] = num;
            
            // تحقق مسبق قبل الاستمرار
            if (forwardCheck() && solveImprovedWithStats()) return true;
            
            grid[row][col] = 0; // تراجع
            backtracksImproved++;
        }
        return false;
    }

    // ============================
    // Min-Conflicts Algorithm
    // ============================

    /**
     * @brief يحل اللوحة باستخدام خوارزمية Min-Conflicts
     * @param maxSteps أقصى عدد من الخطوات قبل الإيقاف
     * @return true إذا تم حل اللوحة
     */
    bool solveMinConflicts(int maxSteps = 10000) {
        // جمع الخانات الفارغة
        vector<pair<int,int>> emptyCells;
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                if (grid[r][c] == 0)
                    emptyCells.push_back({r,c});

        // تهيئة عشوائية للخانات الفارغة
        for (auto &cell : emptyCells) {
            int r = cell.first;
            int c = cell.second;
            vector<int> vals = getPossibleValues(r,c);
            if (vals.empty()) vals = {1,2,3,4,5,6,7,8,9};
            grid[r][c] = vals[rand() % vals.size()];
        }

        // حلقة التحسين
        for (int step = 0; step < maxSteps; step++) {
            stepsMinConflicts++;
            
            // جمع الخانات المتعارضة
            vector<pair<int,int>> conflicts;
            for (auto &cell : emptyCells) {
                int r = cell.first;
                int c = cell.second;
                int conf = 0;
                
                // تحقق من الصف
                for (int i = 0; i < 9; i++)
                    if (i != c && grid[r][i] == grid[r][c]) conf++;
                
                // تحقق من العمود
                for (int i = 0; i < 9; i++)
                    if (i != r && grid[i][c] == grid[r][c]) conf++;
                
                // تحقق من المربع 3x3
                int sr = (r/3)*3, sc = (c/3)*3;
                for (int i=0;i<3;i++)
                    for (int j=0;j<3;j++)
                        if ((sr+i!=r || sc+j!=c) && grid[sr+i][sc+j] == grid[r][c])
                            conf++;
                
                if (conf>0) conflicts.push_back({r,c});
            }

            // إذا لم يكن هناك تعارضات، اللوحة محلولة
            if (conflicts.empty()) return true;

            // اختر خلية متعارضة عشوائياً
            auto cell = conflicts[rand() % conflicts.size()];
            int r = cell.first, c = cell.second;

            // اختر القيمة التي تسبب أقل تعارضات
            int bestVal = grid[r][c];
            int minConf = 100;
            for (int val = 1; val <= 9; val++) {
                grid[r][c] = val;
                int conf = 0;
                
                // حساب التعارضات للقيمة الجديدة
                for (int i = 0; i < 9; i++) {
                    if (i != c && grid[r][i] == val) conf++;
                    if (i != r && grid[i][c] == val) conf++;
                }
                int sr = (r/3)*3, sc = (c/3)*3;
                for (int i=0;i<3;i++)
                    for (int j=0;j<3;j++)
                        if ((sr+i!=r || sc+j!=c) && grid[sr+i][sc+j] == val)
                            conf++;
                
                if (conf < minConf) {
                    minConf = conf;
                    bestVal = val;
                }
            }
            grid[r][c] = bestVal;
        }
        return false;
    }

    // ============================
    // توليد لوحة سودوكو عشوائية
    // ============================

    /**
     * @brief يملأ اللوحة بحل صحيح كامل
     */
    void fillComplete() {
        int numbers[9];
        for (int i = 0; i < 9; i++) numbers[i] = i + 1;
        
        srand(time(0));
        fillRecursive(0, 0, numbers);
    }

    /**
     * @brief دالة مساعدة لملء اللوحة بشكل متكرر
     */
    bool fillRecursive(int row, int col, int numbers[9]) {
        if (row == 9) return true;
        
        int nextRow = (col == 8) ? row + 1 : row;
        int nextCol = (col + 1) % 9;
        
        // خلط الأرقام لضمان عشوائية
        for (int i = 0; i < 9; i++) {
            int r = rand() % 9;
            swap(numbers[i], numbers[r]);
        }
        
        for (int i = 0; i < 9; i++) {
            if (isSafe(row, col, numbers[i])) {
                grid[row][col] = numbers[i];
                if (fillRecursive(nextRow, nextCol, numbers)) return true;
                grid[row][col] = 0;
            }
        }
        return false;
    }

    /**
     * @brief يزيل عدداً معيناً من الخانات من اللوحة
     * @param count عدد الخانات المراد إزالتها
     */
    void removeCells(int count) {
        while (count > 0) {
            int r = rand() % 9;
            int c = rand() % 9;
            if (grid[r][c] != 0) {
                grid[r][c] = 0;
                count--;
            }
        }
    }

    /**
     * @brief يولد لوحة سودوكو عشوائية
     */
    void generateRandom() {
        fillComplete();  // ملء كامل
        removeCells(40); // إزالة 40 خلية لصنع اللغز
    }

    // ============================
    // نسخ واسترجاع اللوحة
    // ============================

    /**
     * @brief يحفظ نسخة من اللوحة الحالية
     */
    void copyOriginal() {
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                original[r][c] = grid[r][c];
    }

    /**
     * @brief يسترجع اللوحة الأصلية
     */
    void restoreOriginal() {
        for (int r = 0; r < 9; r++)
            for (int c = 0; c < 9; c++)
                grid[r][c] = original[r][c];
    }

    // ============================
    // مقارنة الخوارزميات
    // ============================

    /**
     * @brief يقارن أداء الخوارزميات الثلاث
     * @details يحل اللوحة بكل خوارزمية ويعرض الإحصائيات
     */
    void compareSolvers() {
        // حفظ اللوحة الأصلية
        copyOriginal();

        // اختبار DFS العادي
        stepsDFS = backtracksDFS = 0;
        auto start = high_resolution_clock::now();
        bool solvedDFS = solveWithStats();
        auto end = high_resolution_clock::now();
        auto timeDFS = duration_cast<milliseconds>(end - start).count();

        cout << "\nDFS العادي:\n"
             << "  حل = " << (solvedDFS ? "نعم" : "لا") << "\n"
             << "  عدد العقد = " << stepsDFS << "\n"
             << "  عدد التراجعات = " << backtracksDFS << "\n"
             << "  وقت الحل = " << timeDFS << " ms\n";

        // استرجاع اللوحة الأصلية
        restoreOriginal();

        // اختبار DFS المحسّن
        stepsImproved = backtracksImproved = 0;
        start = high_resolution_clock::now();
        bool solvedImp = solveImprovedWithStats();
        end = high_resolution_clock::now();
        auto timeImp = duration_cast<milliseconds>(end - start).count();

        cout << "\nDFS محسّن (MRV + LCV + FC):\n"
             << "  حل = " << (solvedImp ? "نعم" : "لا") << "\n"
             << "  عدد العقد = " << stepsImproved << "\n"
             << "  عدد التراجعات = " << backtracksImproved << "\n"
             << "  وقت الحل = " << timeImp << " ms\n";

        // استرجاع اللوحة الأصلية
        restoreOriginal();

        // اختبار Min-Conflicts
        stepsMinConflicts = 0;
        start = high_resolution_clock::now();
        bool solvedMC = solveMinConflicts();
        end = high_resolution_clock::now();
        auto timeMC = duration_cast<milliseconds>(end - start).count();

        cout << "\nMin-Conflicts:\n"
             << "  حل = " << (solvedMC ? "نعم" : "لا") << "\n"
             << "  عدد الخطوات = " << stepsMinConflicts << "\n"
             << "  وقت الحل = " << timeMC << " ms\n";
    }
};

// ============================
// الدالة الرئيسية
// ============================
int main() {
    Sudoku s;
    int choice;

    while (true) {
        s.printUI();
        cout << "1) إدخال لوحة سودوكو\n";
        cout << "2) حل DFS عادي\n";
        cout << "3) مسح اللوحة\n";
        cout << "4) خروج\n";
        cout << "5) توليد لوحة عشوائية\n";
        cout << "6) حل محسّن (MRV + LCV + FC)\n";
        cout << "7) حل Min-Conflicts\n";
        cout << "8) مقارنة الخوارزميات\n";
        cout << "اختر: ";
        cin >> choice;

        if (choice == 1) s.readFromUser();
        else if (choice == 2) s.solveWithStats();
        else if (choice == 3) s = Sudoku(); // إنشاء كائن جديد (مسح اللوحة)
        else if (choice == 4) break;
        else if (choice == 5) s.generateRandom();
        else if (choice == 6) s.solveImprovedWithStats();
        else if (choice == 7) s.solveMinConflicts();
        else if (choice == 8) s.compareSolvers();
    }

    return 0;
}