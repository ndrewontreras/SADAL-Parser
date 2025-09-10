//
// Created by andrew on 4/17/25.
//

#include "val.h"
#include <cmath>




// 'const Value &op' refers to -> type Value reference variable passed when called in
// parser.cpp

//what do we do for unary plus and minus

Value Value::operator+(const Value &op) const {

    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp + op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp + op.Rtemp);
    }
    // continuing to implement operator overloaded functions
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator+");
}

Value Value::operator-(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp - op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp - op.Rtemp);
    }
    // continuing to implement operator overloaded functions
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator-");
}

Value Value::operator*(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp * op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp * op.Rtemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator*");
}

Value Value::operator/(const Value &op) const {
    if ((op.T == VINT && op.Itemp == 0) || (op.T == VREAL && op.Rtemp == 0.0)) {
        throw std::runtime_error("Run-Time Error: Division by Zero");
    }
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp / op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp / op.Rtemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator/");
}

Value Value::operator%(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp % op.Itemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator%");
}

Value Value::operator==(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp == op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp == op.Rtemp);
    }
    if (T == VSTRING && op.GetType() == VSTRING) {
        return Value(Stemp == op.Stemp);
    }
    if (T == VCHAR && op.GetType() == VCHAR) {
        return Value(Ctemp == op.Ctemp);
    }
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp == op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator==");
}

Value Value::operator!=(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp != op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp != op.Rtemp);
    }
    if (T == VSTRING && op.GetType() == VSTRING) {
        return Value(Stemp != op.Stemp);
    }
    if (T == VCHAR && op.GetType() == VCHAR) {
        return Value(Ctemp != op.Ctemp);
    }
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp != op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator!=");
}

Value Value::operator>(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp > op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp > op.Rtemp);
    }
    if (T == VSTRING && op.GetType() == VSTRING) {
        return Value(Stemp > op.Stemp);
    }
    if (T == VCHAR && op.GetType() == VCHAR) {
        return Value(Ctemp > op.Ctemp);
    }
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp > op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator>");
}

Value Value::operator<(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp < op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp < op.Rtemp);
    }
    if (T == VSTRING && op.GetType() == VSTRING) {
        return Value(Stemp < op.Stemp);
    }
    if (T == VCHAR && op.GetType() == VCHAR) {
        return Value(Ctemp < op.Ctemp);
    }
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp < op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator<");
}

Value Value::operator<=(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp <= op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp <= op.Rtemp);
    }
    if (T == VSTRING && op.GetType() == VSTRING) {
        return Value(Stemp <= op.Stemp);
    }
    if (T == VCHAR && op.GetType() == VCHAR) {
        return Value(Ctemp <= op.Ctemp);
    }
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp <= op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator<=");
}

Value Value::operator>=(const Value &op) const {
    if (T == VINT && op.GetType() == VINT) {
        return Value(Itemp >= op.Itemp);
    }
    if (T == VREAL && op.GetType() == VREAL) {
        return Value(Rtemp >= op.Rtemp);
    }
    if (T == VSTRING && op.GetType() == VSTRING) {
        return Value(Stemp >= op.Stemp);
    }
    if (T == VCHAR && op.GetType() == VCHAR) {
        return Value(Ctemp >= op.Ctemp);
    }
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp >= op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator>=");

}

Value Value::operator&&(const Value &op) const {
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp && op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator&&");
}

Value Value::operator||(const Value &op) const {
    if (T == VBOOL && op.GetType() == VBOOL) {
        return Value(Btemp || op.Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator||");
}

Value Value::operator!() const {
    if (T == VBOOL) {
        return Value(!Btemp);
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for operator!");
}

Value Value::Concat(const Value &op) const {
    if (T == VSTRING && op.GetType() == VSTRING) {
        return Value(op.Stemp + Stemp);
    }
    if (T == VCHAR && op.GetType() == VCHAR) {
        std::string lhs = std::string(1, Ctemp); // Convert Character to String
        std::string rhs = std::string(1, op.Ctemp);
        return Value(lhs + rhs); // Concatenate as Strings
    }
    // Case: String and Character (either order)
    if ((T == VSTRING && op.GetType() == VCHAR) || (T == VCHAR && op.GetType() == VSTRING)) {
        /*
        std::string lhs;
        if (T == VCHAR) {
            lhs = std::string(1, Ctemp); // Convert Character to String
        } else {
            lhs = Stemp; // Use the String value
        }
        */
        std::string lhs = (T == VCHAR) ? std::string(1, Ctemp) : Stemp;

        /*
        std::string rhs;
        if (op.GetType() == VCHAR) {
            rhs = std::string(1, op.Ctemp); // Convert Character to String
        } else {
            rhs = op.Stemp; // Use the String value
        }
        */
        std::string rhs = (op.GetType() == VCHAR) ? std::string(1, op.Ctemp) : op.Stemp;

        return Value(lhs + rhs); // Concatenate as Strings
    }

    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for Concat");
}

Value Value::Exp(const Value &op) const {
    if (T == VREAL && op.GetType() == VREAL) {
        // Refer to this if func Exp is giving incorrect output
        if (Rtemp < 0) {
        }
        return Value(pow(Rtemp, op.Rtemp));
    }
    throw std::runtime_error("Run-Time Error: Illegal Mixed Type Operands for Exp");

}
