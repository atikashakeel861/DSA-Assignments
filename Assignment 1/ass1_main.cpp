#include <iostream>
#include <string>
#include <stack>
#include <vector>
#include <map>
#include <cctype>
#include <stdexcept>
using namespace std;
 

struct SyntaxError  : runtime_error { using runtime_error::runtime_error; };
struct RuntimeError : runtime_error { using runtime_error::runtime_error; };
struct LogicalError : runtime_error { using runtime_error::runtime_error; };
 

 
enum class TokenType { NUMBER, VARIABLE, OPERATOR, LPAREN, RPAREN };
 
struct Token {
    TokenType type;
    string    value;
};
 

 
bool isOpenParen(char c)  { return c == '(' || c == '[' || c == '{'; }
bool isCloseParen(char c) { return c == ')' || c == ']' || c == '}'; }
 
bool isMatchingPair(const string& open, const string& close) {
    return (open == "(" && close == ")") ||
           (open == "[" && close == "]") ||
           (open == "{" && close == "}");
}
 
int precedence(const string& op) {
    if (op == "*" || op == "/") return 2;
    if (op == "+" || op == "-") return 1;
    return 0;
}
 
bool isOperatorChar(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/';
}
 

 
vector<Token> tokenize(const string& expr) {
    vector<Token> tokens;
    size_t i = 0;
 
    while (i < expr.size()) {
 
        // Skip whitespace
        if (isspace((unsigned char)expr[i])) { ++i; continue; }
 
        char c = expr[i];
 
        // --- Integer number ---
        if (isdigit((unsigned char)c)) {
            string num;
            while (i < expr.size() && isdigit((unsigned char)expr[i]))
                num += expr[i++];
            tokens.push_back({ TokenType::NUMBER, num });
            continue;
        }
 
        // --- Variable / identifier ---
        if (isalpha((unsigned char)c) || c == '_') {
            string id;
            while (i < expr.size() && (isalnum((unsigned char)expr[i]) || expr[i] == '_'))
                id += expr[i++];
            tokens.push_back({ TokenType::VARIABLE, id });
            continue;
        }
 
      
        if (isOperatorChar(c)) {
           
            bool prevIsOperandLike = !tokens.empty() &&
                (tokens.back().type == TokenType::NUMBER   ||
                 tokens.back().type == TokenType::VARIABLE ||
                 tokens.back().type == TokenType::RPAREN);
 
            if (!prevIsOperandLike && (c == '+' || c == '-'))
                tokens.push_back({ TokenType::NUMBER, "0" });
 
            tokens.push_back({ TokenType::OPERATOR, string(1, c) });
            ++i;
            continue;
        }
 
        
        if (isOpenParen(c)) {
            tokens.push_back({ TokenType::LPAREN, string(1, c) });
            ++i; continue;
        }
        if (isCloseParen(c)) {
            tokens.push_back({ TokenType::RPAREN, string(1, c) });
            ++i; continue;
        }
 
        // --- Anything else is a syntax error ---
        throw SyntaxError(string("Unexpected character '") + c + "' in the expression.");
    }
 
    return tokens;
}
 

 
void validate(const vector<Token>& tokens) {
 
    if (tokens.empty())
        throw SyntaxError("The expression is empty. Please enter something to evaluate.");
 
    for (size_t i = 0; i < tokens.size(); ++i) {
        const Token& t    = tokens[i];
        bool hasNext      = (i + 1 < tokens.size());
        const Token* next = hasNext ? &tokens[i + 1] : nullptr;
 
        bool curIsOperand  = (t.type == TokenType::NUMBER || t.type == TokenType::VARIABLE);
        bool nextIsOperand = next && (next->type == TokenType::NUMBER ||
                                      next->type == TokenType::VARIABLE);
 
       
        if (i == tokens.size() - 1) {
            if (t.type == TokenType::OPERATOR)
                throw SyntaxError("The expression ends with the operator '" + t.value +
                                  "'. An operand is needed after it.");
            if (t.type == TokenType::LPAREN)
                throw SyntaxError("The expression ends with an opening bracket '" +
                                  t.value + "' that is never closed.");
        }
 
        if (hasNext) {
         
            if (curIsOperand && nextIsOperand)
                throw SyntaxError("'" + t.value + "' and '" + next->value +
                                  "' appear next to each other without an operator between them.");
 
            
            if (t.type == TokenType::OPERATOR && next->type == TokenType::OPERATOR)
                throw SyntaxError("Two operators ('" + t.value + "' and '" + next->value +
                                  "') appear in a row. One of them is probably a typo.");
 
      
            if (t.type == TokenType::OPERATOR && next->type == TokenType::RPAREN)
                throw SyntaxError("Operator '" + t.value +
                                  "' appears right before a closing bracket. An operand is missing.");
 
           
            if (t.type == TokenType::LPAREN && next->type == TokenType::RPAREN)
                throw SyntaxError("Empty brackets '" + t.value + next->value +
                                  "' found. There is no expression inside them.");
        }
    }
}
 

 
vector<Token> toPostfix(const vector<Token>& tokens) {
    vector<Token> output;
    stack<Token>  opStack;
 
    for (const Token& t : tokens) {
 
        if (t.type == TokenType::NUMBER || t.type == TokenType::VARIABLE) {
            output.push_back(t);
 
        } else if (t.type == TokenType::OPERATOR) {
            while (!opStack.empty() &&
                   opStack.top().type == TokenType::OPERATOR &&
                   precedence(opStack.top().value) >= precedence(t.value)) {
                output.push_back(opStack.top());
                opStack.pop();
            }
            opStack.push(t);
 
        } else if (t.type == TokenType::LPAREN) {
            opStack.push(t);
 
        } else if (t.type == TokenType::RPAREN) {
            bool matched = false;
            while (!opStack.empty()) {
                Token top = opStack.top(); opStack.pop();
                if (top.type == TokenType::LPAREN) {
                    if (!isMatchingPair(top.value, t.value))
                        throw SyntaxError("Mismatched brackets: '" + top.value +
                                          "' is closed by '" + t.value + "'.");
                    matched = true;
                    break;
                }
                output.push_back(top);
            }
            if (!matched)
                throw SyntaxError("Closing bracket '" + t.value +
                                  "' has no matching opening bracket.");
        }
    }
 
    while (!opStack.empty()) {
        Token top = opStack.top(); opStack.pop();
        if (top.type == TokenType::LPAREN)
            throw SyntaxError("Opening bracket '" + top.value + "' was never closed.");
        output.push_back(top);
    }
 
    return output;
}
 

 
string postfixToString(const vector<Token>& postfix) {
    string result;
    for (size_t i = 0; i < postfix.size(); ++i) {
        if (i > 0) result += ' ';
        result += postfix[i].value;
    }
    return result;
}
 

 
vector<string> collectVariables(const vector<Token>& tokens) {
    vector<string>      vars;
    map<string, bool>   seen;
    for (const Token& t : tokens) {
        if (t.type == TokenType::VARIABLE && !seen[t.value]) {
            seen[t.value] = true;
            vars.push_back(t.value);
        }
    }
    return vars;
}
 

 
double evaluate(const vector<Token>& postfix, const map<string, double>& vars) {
    stack<double> stk;
 
    for (const Token& t : postfix) {
 
        if (t.type == TokenType::NUMBER) {
            stk.push(stod(t.value));
 
        } else if (t.type == TokenType::VARIABLE) {
            auto it = vars.find(t.value);
            if (it == vars.end())
                throw RuntimeError("No value was given for variable '" + t.value + "'.");
            stk.push(it->second);
 
        } else if (t.type == TokenType::OPERATOR) {
            if (stk.size() < 2)
                throw RuntimeError("Not enough operands for the operator '" + t.value + "'.");
            double b = stk.top(); stk.pop();
            double a = stk.top(); stk.pop();
 
            if (t.value == "+") stk.push(a + b);
            else if (t.value == "-") stk.push(a - b);
            else if (t.value == "*") stk.push(a * b);
            else if (t.value == "/") {
                if (b == 0.0)
                    throw RuntimeError("Division by zero: cannot divide " +
                                       to_string(a) + " by zero.");
                stk.push(a / b);
            }
        }
    }
 
    if (stk.size() != 1)
        throw LogicalError("Expression is logically malformed — " +
                           to_string(stk.size()) + " value(s) left on the stack instead of 1.");
 
    return stk.top();
}
 

 
double readNumber(const string& varName) {
    cerr << "Enter value for " << varName << ": ";
    string line;
    if (!getline(cin, line)) {
        cerr << "Runtime error: could not read value for '" << varName << "'.\n";
        exit(2);
    }
 

    size_t start = line.find_first_not_of(" \t\r\n");
    size_t end   = line.find_last_not_of(" \t\r\n");
    if (start == string::npos) {
        cerr << "Runtime error: no value entered for '" << varName << "'.\n";
        exit(2);
    }
    line = line.substr(start, end - start + 1);
 
  
    size_t pos   = 0;
    bool   valid = true;
    if (!line.empty() && (line[0] == '-' || line[0] == '+')) ++pos;
    bool hasDot = false;
    if (pos == line.size()) valid = false;
    for (size_t k = pos; k < line.size(); ++k) {
        if (line[k] == '.' && !hasDot) { hasDot = true; continue; }
        if (!isdigit((unsigned char)line[k])) { valid = false; break; }
    }
 
    if (!valid) {
        cerr << "Runtime error: '" << line << "' is not a valid number. "
             << "Only numeric values are accepted for variables.\n";
        exit(2);
    }
 
    return stod(line);
}
 

 
int main() {
   
    cerr << "Enter an infix expression:\n> ";
    string expr;
    if (!getline(cin, expr)) {
        cerr << "Error: No input was provided.\n";
        return 1;
    }
 
    //  Stage 1: Tokenize 
    vector<Token> tokens;
    try {
        tokens = tokenize(expr);
    } catch (const SyntaxError& e) {
        cerr << "Syntax error: " << e.what() << "\n";
        return 1;
    }
 
    //  Stage 2: Validate 
    try {
        validate(tokens);
    } catch (const SyntaxError& e) {
        cerr << "Syntax error: " << e.what() << "\n";
        return 1;
    }
 
    //  Stage 3: Convert to postfix 
    vector<Token> postfix;
    try {
        postfix = toPostfix(tokens);
    } catch (const SyntaxError& e) {
        cerr << "Syntax error: " << e.what() << "\n";
        return 1;
    }
 
    
    cout << postfixToString(postfix) << "\n";
 
    // Stage 4: Collect variable values 
    vector<string>      vars = collectVariables(tokens);
    map<string, double> varValues;
 
    if (!vars.empty()) {
        cerr << "\nThis expression has " << vars.size()
             << " variable(s). Please enter a value for each one.\n\n";
        for (const string& v : vars)
            varValues[v] = readNumber(v);   
    }
 
    //  Stage 5: Evaluate 
    double result;
    try {
        result = evaluate(postfix, varValues);
    } catch (const LogicalError& e) {
        cerr << "Logical error: " << e.what() << "\n";
        return 3;
    } catch (const RuntimeError& e) {
        cerr << "Runtime error: " << e.what() << "\n";
        return 2;
    }
 
    if (result == static_cast<long long>(result))
        cout << static_cast<long long>(result) << "\n";
    else
        cout << result << "\n";
 
    return 0;
}