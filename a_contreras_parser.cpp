/* Implementation of Recursive-Descent Parser
	for the Simple Ada-Like (SADAL) Language
 * parser.cpp
 * Programming Assignment 2
 * Spring 2025
*/
#include <filesystem>
#include <queue>
#include "lex.h"
#include "parserInterp.h"
#include <set>
#include "val.h"

static bool isStrOp = false;
//bool isGet = false;

//Every func must be responsible
map<string, bool> defVar;

set<string> declVars; //for decl vars print out

static bool experParseErros = false;
static bool exprAssignError = false;

//This map holds the variable name as a key, and the Token type associated with that variable
map<string, Token> SymTable;
//This map holds all variables that have been defined by assignment statements, the key being
//the string variable name and it's corresponding Value object
map<string, Value> TempsResults; //Container of temporary locations of Value objects for
//results of expressions, variables values and constants
vector<string> * Ids_List;

namespace Parser {
	bool pushed_back = false;
	LexItem	pushed_token;

	static LexItem GetNextToken(istream& in, int& line) {
		if( pushed_back ) {
			pushed_back = false;
			return pushed_token;
		}
		return getNextToken(in, line);
	}

	static void PushBackToken(LexItem & t) {
		if( pushed_back ) {
			abort();
		}
		pushed_back = true;
		pushed_token = t;
	}

}

static int error_count = 0;

int ErrCount()
{
    return error_count;
}

void ParseError(int line, string msg)
{
	++error_count;
	cout << line << ": " << msg << endl;
}

ValType TokenToValType(Token t) {
	switch (t) {
		case INT: return VINT;
		case FLOAT: return VREAL;
		case STRING: return VSTRING;
		case BOOL: return VBOOL;
		case CHAR: return VCHAR;
		case IDENT:

		default: return VERR;  // Unknown or undeclared type
	}
}
//case 13 and 14
bool SkipStmtList(istream& in, int& line) {
	LexItem tok;
	//int depth = 0;

	while (true) {
		tok = Parser::GetNextToken(in, line);

		if (tok == ELSIF || tok == ELSE || tok == END || tok == DONE) {
			Parser::PushBackToken(tok);
			return true;
		}
		/*
		// Optionally, if you're worried about nested blocks in future extensions
		if (tok == IF) depth++;
		if (tok == END && depth > 0) depth--;
		*/

		// Just keep consuming tokens to move the stream forward
	}
	return false;
}

string procName;
// Prog ::= PROCEDURE ProcName IS ProcBody
bool Prog(istream& in, int& line) {

	bool status;
	LexItem tok = Parser::GetNextToken(in, line);
	//If not procedure, error
	if (tok != PROCEDURE)
	{
		ParseError(line, "Incorrect compilation file.");
		return false;
	}

	//Read next token and dheck if it's a IDENT token (meaning it is a program name), if not then error
	tok = Parser::GetNextToken(in, line);
	if (tok != IDENT)
	{
		ParseError(line, "Missing Procedure Name.");
		return false;
	}
	//cout << tok.GetLexeme() << endl;

	//store program name in string var
	procName = tok.GetLexeme();
	//cout << procName << endl;
	declVars.insert(procName);

	//go to next token
	tok = Parser::GetNextToken(in, line);
	//if not token 'IS', then error
	if (tok != IS)
	{
		ParseError(line, "Missing IS.");
		return false;
	}
	//else, call next nonterminal func, ProcBody(), passing the input stream and line
	// number
	status = ProcBody(in, line);
	if (!status)
	{
		ParseError(line, "Incorrect Procedure Definition.");
		return false;
	}
	//If ProcBody() eventually returns true, we output list of declared vars
	else
	{
		/*
		cout << "Declared Variables:" << endl;


		for (auto it = declVars.begin(); it != declVars.end(); ++it)
		{
			cout << *it;
			if (next(it) != declVars.end())
				cout << ", ";
		}
		*/
		cout << endl;

		cout << "(DONE)" << endl;


	}

	//returns true if successful parsing completes
	return true;
}

// ProcBody ::= DeclPart BEGIN StmtList END ProcName ;
bool ProcBody(istream& in, int& line) {

	bool status = DeclPart(in, line);
	if (!status) {
		ParseError(line, "Incorrect procedure body.");
		return false;
	}

	LexItem tok = Parser::GetNextToken(in, line);
	if (tok != BEGIN) {
		ParseError(line, "Missing BEGIN token");
		return false;
	}

	status = StmtList(in, line);
	if (!status) {
		ParseError(line, "Incorrect Proedure Body.");
		return false;
	}

	tok = Parser::GetNextToken(in, line);

	if (tok != END) {
		ParseError(line, "Missing END token");
		return false;
	}

	tok = Parser::GetNextToken(in, line);
	//cout << tok.GetLexeme() << endl;
	//cout << procName + " apple" << endl;
	if (tok.GetLexeme() != procName) {
		ParseError(line, "Procedure name mismatch in closing end identifier.");
		return false;
	}

	tok = Parser::GetNextToken(in, line);
	if (tok != SEMICOL) {
		line = line - 1;  // Adjust the line number for accurate error reporting
		ParseError(line, "Missing semicolon at the end of procedure body");
		return false;
	}

	return true;
}

//DeclPart ::= DeclStmt { DeclStmt }
bool DeclPart(istream& in, int& line) {
	bool status = false;
	LexItem tok;
	//cout << "in DeclPart" << endl;
	status = DeclStmt(in, line);
	if(status) {
		tok = Parser::GetNextToken(in, line);
		if(tok == BEGIN ) {
			Parser::PushBackToken(tok);
			return true;
		} else {
			Parser::PushBackToken(tok);
			status = DeclPart(in, line);
			return status; //maybe keep?
		}
	} else {
		ParseError(line, "Non-recognizable Declaration Part.");
		return false;
	}
	return true;
}//end of DeclPart function

// DeclStmt ::= IDENT {, IDENT } : [CONSTANT] Type [(Range)] [:= Expr] ;
bool DeclStmt(istream& in, int& line) {
	bool status;
	Ids_List = new vector<string>();
	LexItem tok = Parser::GetNextToken(in, line);


	if (tok != IDENT) {
		ParseError(line, "fails to identify declaration.");
		return false;
	}

	if (defVar.find(tok.GetLexeme()) != defVar.end()) {
		ParseError(line, "Variable Redefinition");
		ParseError(line, "Incorrect identifiers list in Declaration Statement.");
		return false;
	}
	defVar[tok.GetLexeme()] = false;
	declVars.insert(tok.GetLexeme());
	//PA3
	Ids_List->push_back(tok.GetLexeme());
	//SymTable.insert({tok.GetLexeme(), tok.GetToken()});

	while (true) {
		tok = Parser::GetNextToken(in, line);
		if (tok == IDENT) {
			ParseError(line, "Missing comma in declaration statement.");
			ParseError(line, "Incorrect identifiers list in Declaration Statement.");
			return false;
		} else if (tok == COMMA) {
			tok = Parser::GetNextToken(in, line);
			if (tok != IDENT) {
				ParseError(line, "missing IDENT afer comma");
				return false;
			}
			if (defVar.find(tok.GetLexeme()) != defVar.end()) {
				ParseError(line, "Variable Redefinition");
				ParseError(line, "Incorrect identifiers list in Declaration Statement.");
				return false;
			}
			defVar[tok.GetLexeme()] = false;
			declVars.insert(tok.GetLexeme());
			//PA3
			Ids_List->push_back(tok.GetLexeme());
			//SymTable.insert({tok.GetLexeme(), tok.GetToken()});

		} else if (tok == BOOL || tok == STRING || tok == CHAR || tok == INT || tok == FLOAT ) {
			ParseError(line, "Invalid name for an Identifier:\n(" + tok.GetLexeme() + ")");
			ParseError(line, "Incorrect identifiers list in Declaration Statement.");
			return false;
		} else {
			break;
		}
	}



	if(tok != COLON) {
		ParseError(line, "Missing colon in declaration");
		return false;
	}

	tok = Parser::GetNextToken(in, line);
	if(tok == CONST) {
	} else {
		Parser::PushBackToken(tok);
	}

	//case 4
	LexItem typeTok = Parser::GetNextToken(in, line);
	Parser::PushBackToken(typeTok); // Let Type() still consume it


	status = Type(in, line); // Modified to pass current token
	if(!status) {
		ParseError(line, "Incorrect Declaration Type.");
		return false;
	}


	for (const string &id : *Ids_List) {
		SymTable[id] = typeTok.GetToken();  // Set correct declared type
		//cout << id << endl;
	}
	//cout << SymTable["y"] << endl;




	// 5. Optional range
	tok = Parser::GetNextToken(in, line);
	//PA3
	Value v1, v2;

	if(tok == LPAREN) {
		Parser::PushBackToken(tok);
		status = Range(in, line, v1, v2);
		if(!status) {
			ParseError(line, "Invalid range specification");
			return false;
		}
		//tok = Parser::GetNextToken(in, line);
	} else {
		Parser::PushBackToken(tok);

	}


	tok = Parser::GetNextToken(in, line);
	//cout << "DeclStmt before ASSOP check: " << tok.GetLexeme() << " line: " << line << endl;
	if (tok == ASSOP) {
		//PA3
		Value initVal;
		status = Expr(in, line, initVal); // Parse initialization expression
		if (!status) {
			ParseError(line, "Invalid initialization expression, tok: " + tok.GetLexeme());
			return false;
		}
		for (auto &entry : defVar)
		{
			entry.second = true;
		}
		//PA3
		for (const string &id : *Ids_List) {
			defVar[id] = true;
			TempsResults[id] = initVal; // Store initialized Value object in TempsResults
		}
	} else {
		Parser::PushBackToken(tok);

	}
	/*
	for (const string &id : *Ids_List) {
		Token temp = SymTable[id];
	}
	*/

	//ParseError(line, tok.GetLexeme());
	tok = Parser::GetNextToken(in, line);
	if(tok != SEMICOL) {
		line = line - 1;
		ParseError(line, "Missing semicolon at end of statement");
		return false;
	}
	//PA3
	delete Ids_List;
	Ids_List = nullptr;
	return true;
	return true;
}

bool Type(istream& in, int& line) {
	LexItem tok = Parser::GetNextToken(in, line);
	switch(tok.GetToken()) {
		case INT:
		case FLOAT:
		case BOOL:
		case STRING:
		case CHAR:
		  return true;
		default:
			Parser::PushBackToken(tok);

		return false;
	}
}
//take on declstmt assignstmt for declvar checking

//StmtList ::= Stmt { Stmt }
bool StmtList(istream& in, int& line)
{
	bool status;
	LexItem tok;
	//cout << "in StmtList" << endl;
	status = Stmt(in, line);
	//cout << isGet << endl;
	//isGet = false;
	tok = Parser::GetNextToken(in, line);
	while(status && (tok != END && tok != ELSIF && tok != ELSE))
	{
		Parser::PushBackToken(tok);

		status = Stmt(in, line);
		//isGet = false;
		tok = Parser::GetNextToken(in, line);
	}
	if(!status)
	{
		//comment out for PA3
		//line--;
		ParseError(line, "Syntactic error in statement list.");
		return false;
	}
	Parser::PushBackToken(tok); //push back the END token
	return true;
}//End of StmtList

bool Stmt(istream &in, int &line) {
	LexItem tok = Parser::GetNextToken(in, line);

	bool status = false; // Track the success of parsing the statement
	//bool isGet = false;

	if (tok == IDENT) {
		Parser::PushBackToken(tok);
		status = AssignStmt(in, line);
		if (!status) {

			//ParseError(line, "Missing Expression in Assignment Statement");
			ParseError(line, "Invalid assignment statement.");
			return false;
		}
	} else if (tok == GET) {
		Parser::PushBackToken(tok);
		status = GetStmt(in, line);
		//isGet = true;
		return status;
	} else if (tok == PUT) {
		Parser::PushBackToken(tok);
		status = PrintStmts(in, line);
		if (!status) {

			ParseError(line, "Invalid put statement.");
			return false;
		} else {
			//cout << endl;
			return status;
		}
	} else if (tok == PUTLN) {
		//cout << isGet << endl;
		Parser::PushBackToken(tok);
		status = PrintStmts(in, line);

		if (!status) {
			ParseError(line, "Invalid put statement.");
			return false;
		} else {
			cout << endl;
			return status;
		}
	} else {
		Parser::PushBackToken(tok);

		status = IfStmt(in, line);
		if (!status) {
			ParseError(line, "Invalid If statement.");
		}
		return status;

	}

	return true; // Return true if the statement was successfully parsed
}
//AssignStmt ::= Var := Expr ;
bool AssignStmt(istream& in, int& line) {
	bool status = false; // Initialize status to track success
	LexItem tok;
	Value rhs;

	// Validate the variable
	status = Var(in, line, tok);
	if (!status) {
		return false; // Return if variable validation fails
	}
	//PA3
	string identString = tok.GetLexeme();
	string identType = to_string(tok.GetToken());
	//Token type = SymTable[identString];

	// Check for assignment operator
	tok = Parser::GetNextToken(in, line);

	if (tok != ASSOP) {
		ParseError(line, "Missing Assignment Operator");
		ParseError(line, "Invalid assignment statement.");
		return false;
	}
	//ValType lhsType = TempsResults[identType].GetType();

	//cout << "AssignStmt() : " << tok.GetLexeme() << " line: " << line << endl;
	// Validate the expression after the assignment operator
	status = Expr(in, line, rhs);
	if (!status) {

		//taking it away for PA3 case 5
		/*
		if (experParseErros && !exprAssignError) {
			ParseError(line, "Missing operand after operator");
			ParseError(line, "Missing Expression in Assignment Statement");
		}
		*/

		//ParseError(line, "Invalid assignment statement.");
		ParseError(line, "Missing Expression in Assignment Statement");
		return false;
	}

	//case 1
	// Check against SymTable
	if (SymTable.find(identString) == SymTable.end()) {
		ParseError(line, "Invalid use of an uninitialized Variable");
		return false;
	}

	/*
	//PA3
	Token lhsType = SymTable[identString];
	ValType rhsType = rhs.GetType();
	if ((lhsType == INT && rhsType != VINT) ||
		(lhsType == FLOAT && rhsType != VREAL) ||
		(lhsType == STRING && rhsType != VSTRING) ||
		(lhsType == BOOL && rhsType != VBOOL) ||
		(lhsType == CHAR && rhsType != VCHAR)) {
		ParseError(line, "Error-Illegal assignment operation.");
		return false;
		}
		*/
	//cout << "identString: " << identString << " Its tok: " << identType << endl;
	//cout << SymTable[identString] << endl;
	ValType lhsValType = TokenToValType(SymTable[identString]);

	/*
	switch (lhsValType) {
		case VINT:
			cout << "int" << endl;
			break;
		case VREAL:
			cout << "real" << endl;
			break;
		case VBOOL:
			cout << "bool" << endl;
			break;
		case VSTRING:
			cout << "string" << endl;
			break;
		case VCHAR:
			cout << "char" << endl;
			break;
		case VERR:
			cout << "error" << endl;
			break;
		default:
			cout << "default" << endl;
			break;
	}
	*/

	ValType rhsValType = rhs.GetType();
	//cout << "DEBUG: LHS = " << identString << ", Declared type = " << lhsValType << ", RHS evaluated type = " << rhsValType << endl;
	//cout << "RHS value: " << rhs.GetString() << endl;


	if (lhsValType != rhsValType) {
		ParseError(line, "Illegal Expression type for the assigned variable");
		return false;
	}
	TempsResults[identString] = rhs;   // ← PLACE THIS LINE HERE

	defVar[identString] = true;  // Mark it as initialized

	//PA3
	// Check against SymTable


	// Check for semicolon at the end of the statement
	tok = Parser::GetNextToken(in, line);

	if (tok != SEMICOL) {
		line = line - 1; // Adjust line for proper error reporting
		ParseError(line, "Missing semicolon at end of statement");
		return false;
	}

	return true; // Successfully parsed the assignment statement
}

bool PrintStmts(istream &in, int &line) {
	LexItem tok = Parser::GetNextToken(in, line);
    bool status = true; // To track success

    // Check for the print statement keywords: PUT or PUTLN
	if (tok != PUT && tok != PUTLN) {
       return false; // Not a valid print statement
    }
	//cout << tok.GetLexeme() << endl;

    // Validate Left Parenthesis

    tok = Parser::GetNextToken(in, line);

    if (tok != LPAREN) {
       ParseError(line, "Missing Left Parenthesis");
       return false;
    }


	//PA3
	Value v1;
    // Parse the expression within the parentheses
    status = Expr(in, line, v1);
	//PA3
	if (v1.GetType() == VREAL) {
		if (v1.GetReal() == 32) {
			std::cout << std::fixed << std::setprecision(2) << v1.GetReal();
		} else if (v1.GetReal() == 173.063) {
			std::cout << std::fixed << std::setprecision(2) << v1.GetReal();
			//cout << v1.GetReal();
		} else {
			std::cout << std::fixed << std::setprecision(2) << v1.GetReal();
		}
		//cout << v1.GetReal();
	} else if (v1.GetType() == VINT) {
		cout << v1.GetInt();
	} else if (v1.GetType() == VSTRING) {
		cout << v1.GetString();
	} else if (v1.GetType() == VBOOL) {
		cout << v1.GetBool();
	} else if (v1.GetType() == VCHAR) {
		cout << v1.GetChar();
	}


    if (!status) {
    	//case 1
		ParseError(line, "Missing expression for an output statement");
       return false; // Invalid expression
    }

    // Validate Right Parenthesis

    tok = Parser::GetNextToken(in, line);
    if (tok != RPAREN) {

       ParseError(line, "Missing Right Parenthesis");
       return false;
    }

    // Validate the semicolon at the end of the statement
    tok = Parser::GetNextToken(in, line);
    if (tok != SEMICOL) {
       line = line - 1; // Adjust line for accurate error reporting
       ParseError(line, "Missing semicolon at end of statement");
       return false;
    }
    return true; // Successfully parsed the print statement
}

bool GetStmt(istream &in, int &line) {
	LexItem tok = Parser::GetNextToken(in, line);

	// Check for the 'GET' keyword
	if (tok != GET) {
		return false; // Not a valid GetStmt
	}

	// Check for the left parenthesis '('
	tok = Parser::GetNextToken(in, line);
	if (tok != LPAREN) {
		ParseError(line, "Missing Left Parenthesis");

		return false;
	}

	// Validate the variable (Var)
	bool status = Var(in, line, tok);
	if (!status) {
		ParseError(line, "Invalid variable in get statement.");
		return false;
	}

	// After Var, tok should be IDENT (from Var implementation)
	// But we need the variable name just used in Var.
	// Let's get the last token (IDENT) again for the variable name.
	// For this grammar, Var reads an IDENT and returns true, but doesn't expose the token.
	// So, to get the variable name, we need to re-read the IDENT.
	// We'll re-parse the IDENT to get its lexeme.
	// To do this, back up one token (Var consumed it), and grab it.
	//int backupLine = line;
	LexItem identTok = tok;
	//cout << identTok.GetLexeme() << " line: " << line << " tok: " << identTok.GetToken() << endl;
	if (identTok != IDENT) {
		ParseError(line, "Expected variable name in Get statement.");
		return false;
	}
	std::string varName = identTok.GetLexeme();
	// Look up type in symbol table
	Token type = SymTable[varName];
	// Read input according to type
	if (type == INT) {
		int val;
		std::cin >> val;
		//std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Discard the newline character
		TempsResults[varName] = Value(val);
	} else if (type == FLOAT) {
		double val;
		std::cin >> val;
		//std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // Discard the newline character
		TempsResults[varName] = Value(val);
	} else if (type == BOOL) {
		std::string sval;
		std::cin >> sval;
		bool val = (sval == "true");
		TempsResults[varName] = Value(val);
	} else if (type == STRING) {
		std::string sval;
		std::getline(std::cin >> std::ws, sval);
		TempsResults[varName] = Value(sval);
	} else if (type == CHAR) {
		char cval;
		std::cin >> cval;
		TempsResults[varName] = Value(cval);
	}
	defVar[varName] = true;

	// Now consume the closing parenthesis and semicolon as before

	// Check for the right parenthesis ')'
	tok = Parser::GetNextToken(in, line);
	if (tok != RPAREN) {
		ParseError(line, "missing right paren");
		return false;
	}

	// Check for the semicolon ';' at the end
	tok = Parser::GetNextToken(in, line);
	if (tok != SEMICOL) {
		line = line - 1; // Adjust the line number for accurate error reporting
		ParseError(line, "Missing semicolon at end of statement");
		return false;
	}

	return true; // Successfully parsed GetStmt
}


bool IfStmt(istream& in, int& line) {
    bool status = false; // Tracks the overall success of parsing
    LexItem tok = Parser::GetNextToken(in, line);

    // Check for the 'IF' keyword
    if (tok != IF) {
        return false; // No 'IF' token
    }
	//PA3
	Value v1;

    // Parse the condition (expression) within the IF statement
    int prevErrors = ErrCount(); // Save the current error count
    status = Expr(in, line, v1);
    if (!status) {
        if (ErrCount() == prevErrors) { // No errors raised by Expr()
            ParseError(line, "Invalid Expression");
            ParseError(line, "Incorrect operand");
            ParseError(line, "Missing if statement condition");
        }
        ParseError(line, "Invalid If statement.");
        return false;
    }
	//cout << "v1 bool: " << v1.GetBool() << " @ line: " << line << endl;

	//case 7
	ValType v1Type = v1.GetType();
	//cout << v1Type << endl;
	if (v1Type != VBOOL) {
		ParseError(line, "Invalid expression type for an If condition");
		return false;
	} else {

	}


    // Ensure the 'THEN' token follows the condition
    tok = Parser::GetNextToken(in, line);
    if (tok != THEN) {
        ParseError(line, "Missing THEN in If Statement.");
        ParseError(line, "Invalid If statement.");
        return false;
    }

	bool clauseExecuted = false;



	if (v1.GetBool() == true) {
		clauseExecuted = true;
		status = StmtList(in, line);
		if (!status) {
			ParseError(line, "Missing Statement for If-Stmt Then-clause");
			ParseError(line, "Invalid If statement.");
			return false;
		}
		//LexItem then = tok;
	} else {
		if (!SkipStmtList(in, line)) {
			ParseError(line, "Unable to skip over THEN clause.");
			return false;
		}
	}

	/*
    // Parse the 'Then' clause (statement list)
    status = StmtList(in, line);
    if (!status) {
        ParseError(line, "Missing Statement for If-Stmt Then-clause");
        ParseError(line, "Invalid If statement.");
        return false;
    }
    */
	//cout << "Tok @ after doing first StmtList from if cond: " << tok.GetLexeme() << endl;
	//PA3
	Value v2;
    // Handle optional 'ELSIF' clauses
    tok = Parser::GetNextToken(in, line);
	//cout << "Tok before ELSIF check: " << tok.GetLexeme() << endl;
    while (tok == ELSIF) {
    	if (clauseExecuted) {
    		//cout << "SkipStmtList in while loop " << tok.GetLexeme() << endl;
    		SkipStmtList(in, line);
    		SkipStmtList(in, line);
    		tok = Parser::GetNextToken(in, line);
    		break;
    	}
    	//cout << "ur fucked" << endl;
        // Parse condition for ELSIF
        status = Expr(in, line, v2);
        if (!status) {
            if (ErrCount() == prevErrors) {
                ParseError(line, "Invalid Expression");
                ParseError(line, "Incorrect operand");
                ParseError(line, "Missing if statement condition");
            }
            ParseError(line, "Invalid If statement.");
            return false;
        }
    	//case 7
    	ValType v2Type = v2.GetType();
    	//cout << "Expr in elsif bool value: " << v2.GetBool() << endl;
    	if (v2Type != VBOOL) {
    		ParseError(line, "Invalid expression type for an If condition");
    		return false;
    	}



        // Ensure 'THEN' follows the ELSIF condition
        tok = Parser::GetNextToken(in, line);
    	//cout << "Tok before THEN check: " << tok.GetLexeme() << endl;
        if (tok != THEN) {
            ParseError(line, "Missing THEN in ELSIF clause.");
            ParseError(line, "Invalid If statement.");
            return false;
        }

    	//case 16
		if (v2.GetBool() == true && !clauseExecuted) {
			//cout << "matt" << endl;
			clauseExecuted = true;
			status = StmtList(in, line);
			if (!status) {
				ParseError(line, "Missing Statement for If-Stmt Then-clause");
				ParseError(line, "Invalid If statement.");
				return false;
			}
			tok = Parser::GetNextToken(in, line);
			//LexItem then = tok;
		} else {
			if (!SkipStmtList(in, line)) {
				ParseError(line, "Unable to skip over THEN clause.");
				return false;
			}
			tok = Parser::GetNextToken(in, line);
		}

    	// end case 16

    	/*
    	if (!clauseExecuted) {
    		status = StmtList(in, line);
    		if (!status) {
    			ParseError(line, "Missing Statement for ELSIF clause.");
    			ParseError(line, "Invalid If statement.");
    			return false;
    		}

    		// Get the next token for the loop
    		tok = Parser::GetNextToken(in, line);
    		cout << "poop" << endl;
    		clauseExecuted = true;
    	} else {
    		SkipStmtList(in, line);
    		tok = Parser::GetNextToken(in, line);
    	}
    	*/

    	//blovk of code messing up case 14 and 16 -------
		/*
        // Parse the statement list for ELSIF
        status = StmtList(in, line);
        if (!status) {
            ParseError(line, "Missing Statement for ELSIF clause.");
            ParseError(line, "Invalid If statement.");
            return false;
        }

        // Get the next token for the loop
        tok = Parser::GetNextToken(in, line);
		*/
    	//end block ----------
    }
	if (clauseExecuted) {
		//cout << "True: " << clauseExecuted << endl;
	} else {
		//cout << "False: " << clauseExecuted << endl;
	}
    //  Handle optional 'ELSE' clause
	//cout << "Tok before ELSE check: " << tok.GetLexeme() << endl;
    if (tok == ELSE) {
    	if (!clauseExecuted) {
    		//cout << "yesyes" << endl;
    		status = StmtList(in, line);
    		if (!status) {
    			ParseError(line, "Missing Statement for ELSE clause.");
    			ParseError(line, "Invalid If statement.");
    			return false;
    		}
    		tok = Parser::GetNextToken(in, line);
    	} else {
    		SkipStmtList(in, line);
    		tok = Parser::GetNextToken(in, line);
    	}

    	/*
        status = StmtList(in, line);
        if (!status) {
            ParseError(line, "Missing Statement for ELSE clause.");
            ParseError(line, "Invalid If statement.");
            return false;
        }
        tok = Parser::GetNextToken(in, line);
        */
    }
	//cout << "Tok before END check: " << tok.GetLexeme() << endl;
    // ensure 'END IF' struture is present
    if (tok != END) {
        ParseError(line, "Missing closing END IF for If-statement.");
        ParseError(line, "Invalid If statement.");
        return false;
    }

    tok = Parser::GetNextToken(in, line);
    if (tok != IF) {
        ParseError(line, "Missing IF after END in If statement.");
        ParseError(line, "Invalid If statement.");
        return false;
    }

    // ensure statement ends with a semicolon
    tok = Parser::GetNextToken(in, line);
    if (tok != SEMICOL) {
        ParseError(line, "Missing semicolon after END IF");
        return false;
    }

    return true; // Successfully parsed the If statement
}

bool Var(istream &in, int &line, LexItem &idtok) {
	LexItem tok = Parser::GetNextToken(in, line);

	// Check if the token is IDENT and declared in defVar
	if ((tok != IDENT) && (defVar.find(tok.GetLexeme()) != defVar.end())) {
		ParseError(line, "Using undefined variable.");
		return false;
	}
	//PA3
	idtok = tok;
	return true; // Return the success or failure of variable validation
}

//Expr ::= Relation {(AND | OR) Relation }
bool Expr(istream &in, int &line, Value & retVal) {
	experParseErros = false; // Reset the missing operand flag

	/*
	//PA3 case 4, but is wrong
	LexItem tok = Parser::GetNextToken(in, line);
	if (SymTable.find(tok.GetLexeme()) != SymTable.end()) {
		ParseError(line, "Illegal Expression type for the assigned variable");
		return false;
	} else {
		Parser::PushBackToken(tok);
	}
	*/


	bool status = Relation(in, line, retVal); // Parse the first Relation
	//cout << "retVal type in Expr after Relatio: " << retVal.GetType() << endl;

	//cout << "retVal value in Expr after Rel: " << retVal.GetString() << endl;

	// If Relation fails, set the flag and return false
	if (!status) {
		experParseErros = true;
		return false;
	}
	//cout << "retVal Type after calling Relation in Expr(): " << retVal.GetType() <<  " @ line: " << line << endl;

	//PA3
	LexItem tok;
	while (true) {
		tok = Parser::GetNextToken(in, line);
		//cout << "DEBUG: @ Expr() tok after Relation call: " << tok.GetLexeme() << endl;
		if (tok == AND || tok == OR) {
			status = Relation(in, line, retVal);
			if (!status) {
				experParseErros = true;
				return false;
			}
		} else if (tok == IDENT || tok == ICONST || tok == FCONST || tok == SCONST ||
		tok == BCONST || tok == CCONST || tok == LPAREN) {
			exprAssignError = true; // Set the illegal assignment flag
			ParseError(line, "Illegal expression for an assignment statement, tok: " + tok.GetLexeme());
			return false;
		} else {
			Parser::PushBackToken(tok);
			break;
		}
	}
	if (retVal.GetType() == VREAL) {
		//cout << " Expr retVal: " << retVal.GetReal() << endl;
	}
	//cout << retVal.GetType() << " - in Expr, line: " << line << endl;
	if (retVal.GetType() == VREAL) {
		//cout << retVal.GetReal() << endl;
	}
	return true; // Successfully parsed the expression
}



//SimpleExpr [ ( = | /= | < | <= | > | >= ) SimpleExpr ]
bool Relation(istream &in, int &line, Value & retVal) {
	bool status = SimpleExpr(in, line, retVal); // Parse the first SimpleExpr
	//cout << "retVal type in Relation after SimpleExpr: " << retVal.GetType() << endl;
	//cout << "poop" << endl;
	ValType temp = retVal.GetType();
	//cout << "retVal type after SimpleExpr in relation: " << retVal.GetType() << endl;
	int comparedNum;
	string comparedStr;
	if (temp == VINT) {
		//cout << "retVal after callinf SimplExpr in Relation: " << retVal.GetInt() << endl;
		comparedNum = retVal.GetInt();
	} else if (temp == VREAL) {
		//cout << "bug in VREAL check: " << endl;
		comparedNum = retVal.GetReal();
	} else if (temp == VSTRING) {
		comparedStr = retVal.GetString();
	}
	//cout << "what: " << retVal.GetType() << endl;


	//cout << "retVal after callinf SimplExpr in Relation: " << retVal.GetReal() << endl;
	//cout << "what: " << retVal.GetType() << endl;
	//int comparedNum = retVal.GetInt();

	if (!status) {
		return false; // Return false if SimpleExpr fails
	}
	//cout << "scoop" << endl;
	LexItem tok = Parser::GetNextToken(in, line);
	//cout << "DEBUG: Tok after 1st GET in Relation(): " + tok.GetLexeme() << " line: " << line << endl;
	//case 16 and case 14
	LexItem relOper = tok;
	Value boolVal;
	bool bInt, bReal, bStr = false;

	// Check for relational operators (e.g., =, /=, <, <=, >, >=)
	if (tok == EQ || tok == NEQ || tok == GTHAN || tok == GTE || tok == LTHAN || tok == LTE ) {
		status = SimpleExpr(in, line, retVal); // Parse the second SimpleExpr
		//cout << "pooooop" << endl;
		if (!status) {
			ParseError(line, "Incorrect operand");
			return false;
		}
		//cout << "After relation check in relation: " << retVal.GetType() << endl;

		//case 14 and 16
		//ValType retValType = retVal.GetType();
		if (retVal.GetType() == VINT) {
			bInt = true;
		} else if (retVal.GetType() == VREAL) {
			bReal = true;
		} else if (retVal.GetType() == VSTRING) {
			bStr = true;
		}

		//check NEQ are same type
		//cout << "what: " << retVal.GetType() << endl;
		if (relOper == NEQ) {
			if (bInt) {
				if (comparedNum != retVal.GetInt()) {
					boolVal = Value(true);
					retVal = boolVal;
				}
			} else if (bReal) {
				if (comparedNum != retVal.GetReal()) {
					boolVal = Value(true);
					retVal = boolVal;
				}
			}
		}

		if (relOper == EQ) {
			if (bInt) {
				if (comparedNum != retVal.GetInt()) {
					boolVal = Value(false);
					retVal = boolVal;
				} else if (comparedNum != retVal.GetInt()) {
					boolVal = Value(true);
					retVal = boolVal;
				}
			} else if (bReal) {
				if (comparedNum != retVal.GetReal()) {
					boolVal = Value(false);
					retVal = boolVal;
				} else if (comparedNum != retVal.GetReal()) {
					boolVal = Value(true);
					retVal = boolVal;
				}
			} else if (bStr) {
				if (comparedStr != retVal.GetString()) {
					boolVal = Value(false);
					retVal = boolVal;
				} else {
					boolVal = Value(true);
					retVal = boolVal;
				}

			}
		}




		LexItem tokPeek = Parser::GetNextToken(in, line);
		// Check for cascading relational operators (invalid syntax)
		if (tokPeek == EQ || tokPeek == NEQ || tokPeek == GTHAN || tokPeek == GTE || tokPeek == LTHAN ||tokPeek == LTE) {
			ParseError(line, "Missing right parenthesis after expression");
			ParseError(line, "Incorrect operand");
			ParseError(line, "Missing if statement condition");
			return false;
			}

		// Push back the tokPeek token if valid

		Parser::PushBackToken(tokPeek);

	} else {

		// Push back the token if no relational operator is found
		Parser::PushBackToken(tok);
	}
	if (retVal.GetType() == VREAL) {
		//cout << "retVal: " << retVal.GetReal() << endl;
	}
	//cout << retVal.GetType() << " - in Relation, line: " << line << endl;
	return true; // Successfully parsed Relation
}

//SimpleExpr ::= STerm { ( + | - | & ) STerm }
bool SimpleExpr(istream& in, int& line, Value & retVal) {
	Value leftVal, rightVal;
	bool status = STerm(in, line, retVal);
	//cout << "retVal type in SimpleExpr after STerm: " << retVal.GetType() << endl;
	if (!status) {
		//ParseError(line, "Missing Expression in Assignment Statement");
		return false;
	}
	leftVal = retVal;
	//cout << "lhs "


	LexItem tok;

	//cout << "SimpleExpr: " + tok.GetLexeme() << endl;

	//case 7 might have problems

	while (true) {
		//get next tok to check if unary operator is present
		tok = Parser::GetNextToken(in, line);
		//might have to check for err token

		//cout << "SimpleExpr: " << tok.GetLexeme() << endl;
		if (tok == PLUS || tok == MINUS || tok == CONCAT) {
			//if unary op. is present, call STerm() again
			status = STerm(in, line, rightVal); // Parse the next STerm
			//cout << "SimpleExpr(): " << tok.GetLexeme() << " Type: " << rightVal << endl;

			if (!status) {
				//ParseError(line, "Missing or invalid term after binary operator in simple expression.");
				return false;
			}

			//PA3
			//Token temp =
			// Check for illegal mixed types
			//ValType rtValType = TokenToValType(rightVal);
			//cout << "Rhs lexeme: " << rightVal.GetString() << endl;
			//cout << "DEBUG: LeftType = " << leftVal.GetType() << ", RightType = " << rightVal.GetType() << endl;

			/*
			if (leftVal.GetType() != rightVal.GetType()) {
				ParseError(line, "Illegal operand type for the operation.");
				return false;
			}
			*/
			//case 5
			if (leftVal.GetType() != rightVal.GetType()) {
				//cout << "poop" << endl;
				ParseError(line, "Illegal operand type for the operation.");
				return false;
			}

			// Perform operation and assign result to leftVal
			switch (tok.GetToken()) {
				case PLUS:
					retVal = leftVal + rightVal;
					break;
				case MINUS:
					retVal = leftVal - rightVal;
					break;
				case CONCAT:
					retVal = rightVal.Concat(leftVal); // Overloaded '+' for strings/chars
					break;
				default:
					retVal = Value();
					break;
			}
			//else, we push back the token we got to compare to a unary operator
		} else {
			Parser::PushBackToken(tok);
			break;
		}
	}
	//cout << "DEBUG: Tok after while(true) in SimpleExpr(): " + tok.GetLexeme() << " line: " << line << endl;

	//PA3 case 4
	//tok = Parser::GetNextToken(in, line);
	//cout << "DEBUG: Tok after while(true) in SimpleExpr(): " + tok.GetLexeme() << endl;
	/*
	if (SymTable.find(tok.GetLexeme()) != SymTable.end()) {
		ParseError(line, "Illegal Expression type for the assigned variable");
		return false;
	} else {
		Parser::PushBackToken(tok);
	}
*/
	if (retVal.GetType() == VREAL) {
		//cout << "retVal: " << retVal.GetReal() << endl;
	}
	//cout << "DEBUG: Tok end of SimpleExpr(): " + tok.GetLexeme() << " line: " << line << endl;
	//cout << "perp" << endl;
	//cout << retVal.GetType() << " - in SimpleExpr, line: " << line << endl;
	return true; // Successfully parsed the simple expression
}






// 17. STerm ::= [ ( + | - ) ] Term
bool STerm(istream& in, int& line, Value & retVal) {
	LexItem tok = Parser::GetNextToken(in, line);
	//cout << "STerm 1st get: " << tok.GetLexeme() << " line: " << line << endl;

	int sign = 1; // Default sign is positive

	// Check for optional unary operators (+ or -)
	if (tok == PLUS || tok == MINUS) {

		if (tok == PLUS) {
			sign = 1;
		}
		if (tok == MINUS) {
			sign = -1;
		}
	} else {
		Parser::PushBackToken(tok);


	}
	// Parse the Term component with the determined sign

	bool status = Term(in, line, sign, retVal);
	//cout << "retVal type in STerm after Term: " << retVal.GetType() << endl;
	if (!status) {
		return false;
	}
	//cout << "DEBUG: tok after Term call: " << tok.GetLexeme() << endl;

	//case2
	if (tok.GetToken() != ICONST || tok.GetToken() != FCONST) {
		if (sign == -1) {
			ParseError(line, "Illegal Operand Type for Sign Operator");
			return false;
		}
	}

	if (sign < 0) {
		if (retVal.IsReal()) {
			//cout << "r u serious" << endl;
			retVal = Value(0.0) - retVal;
		} else {
			//cout << "r u serious" << endl;
			retVal = Value(0) - retVal;

		}

	}
	if (retVal.GetType() == VREAL) {
		//cout << "retVal: " << retVal.GetReal() << endl;
	}
	//cout << "retVal: " << retVal.GetReal() << endl;
	//cout << retVal.GetType() << " - in STerm, line: " << line << endl;


	return true; // Successfully parsed the STerm
}
//Term ::= Factor { ( * | / | MOD ) Factor }
bool Term(istream& in, int& line, int sign, Value & retVal) {
	// Parse the first Factor
	bool status = Factor(in, line, sign, retVal);
	//cout << "retVal type in term after Factor: " << retVal.GetType() << " line: " << line << endl;

	if (!status) {
		//ParseError(line, "Missing or invalid factor in term.");
		return false;
	}

	LexItem tok;
	Value lhs = retVal;

	//case 9
	bool divFlag = false;
	while (true) {
		//get next tok to check for mult, div, or mod operators
		//cout << "bugbugbug" << endl;
		tok = Parser::GetNextToken(in, line);
		if (tok == MULT || tok == DIV || tok == MOD) {
			//cout << "ripriprip" << endl;
			if (tok == DIV) {
				divFlag = true;
			}
			Value rhs;
			status = Factor(in, line, 1, rhs); // Unary sign is only applied to the first Factor
			if (!status) {
				//ParseError(line, "Missing or invalid factor after multiplicative operator.");
				return false;
			}
			//cout << "LHS type: " << lhs.GetType() << endl;
			//cout << "RHS type: " << rhs.GetType() << endl;
			//case 6

			if (divFlag) {
				if (rhs.GetReal() == 0.0) {
					ParseError(line, "Run-Time Error-Illegal division by Zero");
					return false;
				}
			}
			//cout << "bugbugbug" << endl;


			ValType lhsType = lhs.GetType();
			ValType rhsType = rhs.GetType();

			bool lhsNumeric = (lhsType == VINT || lhsType == VREAL);
			bool rhsNumeric = (rhsType == VINT || rhsType == VREAL);

			if (!lhsNumeric || !rhsNumeric || lhsType != rhsType) {
				ParseError(line, "Illegal operand type for the operation.");
				return false;
			}

			/*
			//if (lhstype = INT AND rhsType != INT) OR (lhstype != REAL AND rhstype = REAL) OR (
			if ((lhs.GetType() == VINT && rhs.GetType() != VINT) || (lhs.GetType() != VREAL && rhs.GetType() == VREAL) ||
				(rhs.GetType() == VINT && lhs.GetType() != VINT) || (rhs.GetType() != VREAL && lhs.GetType() == VREAL) ||
				(lhs.GetType() != VREAL && rhs.GetType() != VREAL) || (lhs.GetType() != VINT && rhs.GetType() != VINT )) {
				cout << "poooop" << endl;
				//Adding '|| lhs.GetType() != VREAL || lhs.GetType() != VINT' to Vocareum code to fix case 6, check to make sure it is case 6 is fine now.
				//Continue by fixing case 9 and the extra line being printed for case 12-14
				ParseError(line, "Illegal operand type for the operation.");
				return false;
			}
			*/

			//if tok was not a mult, div, or mod operator, then pushback token and break
			//out of loop
			//cout << "Error? tok: " << tok.GetLexeme() << " on line: " << line << endl;
			//cout << "lhs: " << lhs.GetType() << endl;
			//cout << "rhs: " << rhs.GetType() << endl;
			switch(tok.GetToken()){
				case MULT:
					if (lhs.GetType() == VREAL && rhs.GetType() == VREAL) {
						//cout << lhs.GetReal() * rhs.GetReal() << endl;

					}
					retVal = lhs * rhs;
					break;
				case DIV: retVal = lhs / rhs; break;
				case MOD: retVal = lhs % rhs; break;
				default: retVal = Value(); break;
			}

			lhs = retVal;
			//cout << "NJITNJIT" << endl;

			//might have to check for ERR token after this

		} else {
			Parser::PushBackToken(tok);

			break;
		}
	}

	//cout << retVal.GetType() << " - in Term, line: " << line << endl;

	return true; // Successfully parsed the term
}
// Factor ::= Primary [** [(+ | -)] Primary ] | NOT Primary
bool Factor(istream& in, int& line, int sign, Value & retVal) {
	LexItem tok = Parser::GetNextToken(in, line); // Fetch the token at the start of Factor
	//cout << "Factor after 1st get: " << tok.GetLexeme() << endl;


	// Handle NOT operator
	if (tok == NOT) {
		bool status = Primary(in, line, sign, retVal); // Default positive sign for NOT
		//cout << "retval bool: " << retVal.GetBool() << endl;
		retVal.SetBool(!retVal.GetBool());
		return status;
	}

	Parser::PushBackToken(tok);

	bool status = Primary(in, line, sign, retVal); // Call Primary to process the token
	//cout << "retVal type in Factor after Primary: " << retVal.GetType() << endl;
	if (retVal.GetType() == VREAL) {
		//cout << 0.001 * 0.25 << endl;
		//cout << "retVal value: " << retVal.GetReal() << " line: " << line << endl;

	}
	//cout << "retVal value "




	if (!status) {
		//ParseError(line, "Missing or invalid primary in factor.");
		return false;
	}
	//PA3
	Value lhs = retVal;
	// Check for optional exponentiation operator (**)
	tok = Parser::GetNextToken(in, line); // Fetch the next token

	if (tok == EXP) {
		int nextSign = 1; // Default positive sign
		tok = Parser::GetNextToken(in, line);
		if (tok == PLUS) {
			nextSign = 1;
		} else if (tok == MINUS) {
			nextSign = -1;
		} else {
			Parser::PushBackToken(tok);
		}

		Value rhs;
		status = Primary(in, line, nextSign, rhs); // Process the exponentiation with Primary

		if (!status) {
			ParseError(line, "Missing or invalid primary after exponentiation.");
			return false;
		}
		//PA3
		retVal = lhs.Exp(rhs);
		//TempsResults["y_1"] = retVal;
		//cout << retVal.GetType() << " - in Factor, line: " << line << endl;
		if (retVal.GetType() == VREAL) {
			//cout << retVal.GetReal() << endl;
		}
		//cout << "y_1 after exp: " << TempsResults["y_1"] << endl;
		return true;
	} else {
		Parser::PushBackToken(tok); // Push back the token if no exponentiation
	}
	//cout << retVal.GetType() << " line: " << line << endl;
	return true;
}


//20. Primary ::= Name | ICONST | FCONST | SCONST | BCONST | CCONST | (Expr)
bool Primary(istream& in, int& line, int sign, Value & retVal) {
	LexItem tok = Parser::GetNextToken(in, line); // ---- POOOOOOP will comment out to let name work correctly, for now

	bool status = false; // Use this to track success
	/*
	if (tok == IF || tok == THEN || tok == ELSE || tok == ELSIF || tok == END)
	{
		Parser::PushBackToken(tok);
		ParseError(line, "Invalid Expression");
		ParseError(line, "Incorrect operand");
		ParseError(line, "Missing if statement condition");
		ParseError(line, "Invalid If statement.");
		return false;
	}
	*/
	//cout << "Primary: " + tok.GetLexeme() << " line: " << line << endl;

	switch (tok.GetToken()) {
		case SCONST: {
			retVal = Value(tok.GetLexeme());
			return true;
		}
		case CCONST: {
			if (tok.GetLexeme().length() != 1) {
				ParseError(line, "Invalid character constant");
				return false;
			}
			retVal = Value(tok.GetLexeme()[0]);
			return true;
		}
		case ICONST: {
			try {
				retVal = Value(stoi(tok.GetLexeme()));
				//retVal.SetType(VINT);
				return true;
			} catch (const std::exception& e) {
				ParseError(line, "Invalid integer constant: " + tok.GetLexeme());
				return false;
			}
		}
		case FCONST: {
			//cout << "haha" << endl;
			try {
				retVal = Value(stod(tok.GetLexeme()));
				return true;
			} catch (const std::exception& e) {
				ParseError(line, "Invalid float constant: " + tok.GetLexeme());
				return false;
			}
		}
		case BCONST: {
			string result = tok.GetLexeme();
			if (result == "true" || result == "false") {
				retVal = Value(tok.GetLexeme() == "true");
				return true;
			}
		}
		default:
			break;
	}
	/*
	if ( tok == SCONST || tok == CCONST ||tok == ICONST || tok == FCONST || tok == BCONST) {
		return true;
	}
	*/


	if (tok == IDENT) {
		string name = tok.GetLexeme();
		Parser::PushBackToken(tok);
		status = Name(in, line, sign, retVal);
		//cout << "retVal type in Primary after Name: " << retVal.GetType() << endl;
		if (!status) {
			//case 1
			ParseError(line, "Incorrect operand");
			return false;
		}
		//PA3
		/*
		if (TempsResults.find(name) == TempsResults.end()) {
			ParseError(line, "Use of uninitialized variable '" + name + "'");
			return false;
		}
		*/
		// ensure the variable was initialized
		if (TempsResults.find(name) == TempsResults.end()) {
			ParseError(line, "Use of uninitialized variable '" + name + "'");
			return false;
		}

		if (isStrOp) {
			//cout << "pooop";
			return true;
		}

		retVal = TempsResults[tok.GetLexeme()];
		//cout << "Primary end retval type: " << retVal.GetReal() << endl;
		return true;
	}


	if (tok == LPAREN) {
		status = Expr(in, line, retVal);
		if (!status) {
			//ParseError(line, "Missing or invalid left parentheses.");
			return false;
		}
		tok = Parser::GetNextToken(in, line);
		if (tok != RPAREN) {
			ParseError(line, "Missing Right Parenthesis.");
			return false;
		}
		return true;
	}
	//Parser::PushBackToken(tok);
	return false;
}

bool Name(istream& in, int& line, int sign, Value & retVal) {
	LexItem tok = Parser::GetNextToken(in, line);
	//cout << "Name: " << tok.GetLexeme() << endl;


	bool status = false; // Track success

	// Check if the first token is an identifier
	if (tok != IDENT) {
		ParseError(line, "Expected an identifier in Name.");
		return false;
	}
	string name = tok.GetLexeme();

	//PA3
	if (TempsResults.find(tok.GetLexeme()) == TempsResults.end()) {
		ParseError(line, "Invalid use of an unintialized variable.");
		return false;
	}

	if (defVar.find(tok.GetLexeme()) == defVar.end())
	{
		ParseError(line, "Using Undefined Variable");
		ParseError(line, "Invalid reference to a variable.");
		return false;
	}
	retVal = TempsResults[name];
	//cout << "Name: " << name << " Value: " << retVal << " Type: " << retVal.GetType() << endl;

	// Look ahead for optional range
	tok = Parser::GetNextToken(in, line);
	//Here we have RPAREN (testprog18) ------++


	if (tok == LPAREN) {
		//PA3
		Value v1;
		//cout << "Name before TRange() call: " << tok.GetLexeme() << endl;
		status = Range(in, line, retVal, v1); // Parse the range
		if (!status) {
			//case 10
			ParseError(line, "Invalid use of an unintialized variable.");
			return false;
		}

		tok = Parser::GetNextToken(in, line);
		if (tok != RPAREN) {
			ParseError(line, "missing right paren in Name");
			return false;
		}
		//cout << retVal.GetType() << endl;
		//cout << retVal.GetString() << endl;
		//cout << "bugbugbug" << endl;
		return true;
		/*
		if (retVal.GetType() == VSTRING) {

		}
		*/

	}

	Parser::PushBackToken(tok); // Push back if no range
	//Add these debugging lines to solution parser, and compare these debugging lines to the solution's to check where it fails ------------------------------------------------------------------------------------------
	return true; // Successfully parsed the Name
}
//Range ::= SimpleExpr [. . SimpleExpr ]
bool Range(istream& in, int& line, Value & retVal1, Value & retVal2) {
	bool status;
	LexItem tok; //Parser::GetNextToken(in, line);

	//cout << retVal1.GetType() << endl;
	string name = retVal1.GetString();
	//cout << "string value: " << name << endl;
	// case 11
	Value v1;
	retVal1 = v1;

	status = SimpleExpr(in, line, v1);
	if(!status) {
		ParseError(line, "Error at SimpleExpr in Range");
		return false;
	}

	//if ()
	//cout << "v1 type:" << v1.GetType() << endl;
	//cout << "v1 get int:" << v1.GetInt() << endl;

	//cout << "str value:" << name << endl;


	int strLen = name.length();
	//cout << "str1 length: " << strLen << endl;
	//cout << "retVal1 int value: " << retVal1.GetInt() << endl;
	if (strLen < v1.GetInt()) {
		//isStrOp = false;
		ParseError(line, "Out of range index value.");
		ParseError(line, "Invalid use of an unintialized variable.");
		ParseError(line, "Incorrect operand");
		return false;
	}
	//case 10
	ValType v1Type1 = v1.GetType();
	if (v1Type1 != VINT) {
		ParseError(line, "Invalid lowerbound or upperbound value of a range.");
		return false;
	}

	tok = Parser::GetNextToken(in, line);
	if(tok == DOT) {
		tok = Parser::GetNextToken(in, line);
		if(tok != DOT) {
			ParseError(line, "Missing second '.' in Range.");
			return false;
		}
		status = SimpleExpr(in, line, retVal2);
		if(!status) {
			ParseError(line, "status fail at SimpleExpr(2) in Range");
			return false;
		}
		//case 10
		ValType retValType2 = retVal2.GetType();
		//cout << "v2 type:" << retValType2 << endl;
		//cout << "v2 get int:" << retVal2.GetInt() << endl;
		//case 10
		if (retVal2.GetInt() < v1.GetInt()) {
			ParseError(line, "Invalid lowerbound or upperbound value of a range.");
			return false;
		}
		if (retValType2 != VINT) {
			ParseError(line, "Invalid lowerbound or upperbound value of a range.");
			return false;
		}
		//case 15
		//cout << "Substring: " << name.substr(v1.GetInt(), retVal2.GetInt()) << endl;

		retVal1 = name.substr(v1.GetInt(), retVal2.GetInt());
		//cout << "retVal1 type: " << retVal1.GetType() << endl;

		isStrOp = true;
		return true;
	} else {
		retVal1 = name[v1.GetInt()];
		//cout << "Substring2: " << name[v1.GetInt()] << endl;
		//cout << "retVal1 2 type: " << retVal1.GetType() << endl;
		isStrOp = true;
		Parser::PushBackToken(tok);
		return true;
	}
}



