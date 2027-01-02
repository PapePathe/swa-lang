#pragma once

#include <lexer/tokentype.h>

#include <string>
#include <unordered_map>

enum class TypeKind;

enum class ErrorId {
  MissingDialectLine,
  UnknownDialect,
  WrongDialectKeyword,
  StartInModule,
  FunctionDefinedTwice,
  UnknownModule,
  UnknownLibrary,
  UnexpectedEndOfFile,
  UnexpectedToken,
  UnexpectedType,
  ReservedName,
  FunctionInBlock,
  IncompleteMap,
  UnsupportedMapKey,
  ExpectedExpression,
  UnclosedCall,
  UnclosedIndex,
  UnclosedArrayType,
  ArrayElementsNotSeparated,
  JumpWithoutSemicolon,
  StatementWithoutSemicolon,
  FormattedPrintWithoutSemicolon,
  AssignmentWithoutSemicolon,
  DeclarationWithoutSemicolon,
  ConstantWithoutValue,
  ByteLiteralSize,
  IntOutOfRange,
  Int64OutOfRange,
  FloatOutOfRange,
  ArraySizeOutOfRange,
  EmptyPrint,
  EmptyFormattedPrint,
  PrintFormatNotAString,
  SingleReturnType,
  UnknownName,
  UnsupportedGlobal,
  UnsupportedGlobalMap,
  GlobalNotConstant,
  ConstantNotKnown,
  UnsupportedConstant,
  ConstantNeedsItself,
  ConstantChanged,
  ConstantShared,
  IncompatibleType,
  IncompatibleValues,
  VariableDeclaredTwice,
  OneValueForSeveralVariables,
  WrongValueCount,
  NotAssignable,
  AssignmentToNonVariable,
  AddressOfNonVariable,
  IfConditionNotBool,
  WhileConditionNotBool,
  JumpOutsideLoop,
  MainReturnNotInt,
  TooManyMainArguments,
  FirstMainArgumentNotInt,
  SecondMainArgumentNotSlice,
  MissingReturn,
  MissingReturnValue,
  WrongReturnCount,
  IncompatibleReturnType,
  WrongArgumentCount,
  IncompatibleArgument,
  SizeOfNonArray,
  ErrorMessageNotAString,
  StringOfNonError,
  AssertionNotBool,
  UnsupportedPrint,
  FormattedError,
  FormattedValues,
  FormattedSlice,
  FormattedArray,
  DepInsideFunction,
  DepWithoutLibrary,
  DepArgumentType,
  DepReturnType,
  MismatchedArithmetic,
  UnsupportedArithmetic,
  UnsupportedArrayMaths,
  DivisionByZero,
  DivisionByMinusOne,
  UnknownDivisor,
  DivisorMayBeMinusOne,
  UnknownDivisorOfArray,
  ArithmeticOnBools,
  UnsupportedMinus,
  NotOfNonBool,
  LogicalOperandNotBool,
  MismatchedComparison,
  UnsupportedComparison,
  ErrorComparison,
  IndexOfNonArray,
  IndexNotInt,
  NegativeIndex,
  IndexOutOfBounds,
  IndexOutsideList,
  EmptyPointer,
  IndexInEmptyArray,
  EmptyArrayLiteral,
  MixedArrayLiteral,
  CallOfNonFunction,
  NotCallable,
  UndefinedStruct,
  RecursiveStruct,
  StructDefinedTwice,
  GlobalDefinedTwice,
  FieldDefinedTwice,
  UnknownField,
  FieldOfNonStruct,
  NotAddressable,
  ParameterChanged,
  AddressReturned,
  AddressOutlivesBlock,
  AddressOutlivesFunction,
  MapReadWithoutError,
  AnyCannotHold,
  AnyReadWithoutError,
  AnyNotRead,
  ErrorNeverChecked,
  ErrorThrownAway,
  ErrorThrownAwayWithValues,
  ErrorNotLast,
};

struct Message {
  std::string title;
  std::string label;
  std::string help;
};

struct Messages {
  std::string errorWord;
  std::string typeErrorWord;
  std::string codegenErrorWord;
  std::string helpWord;
  std::string intToInt64Help;
  std::string int64ToIntHelp;
  std::unordered_map<TokenType, std::string> tokens;
  std::unordered_map<TypeKind, std::string> types;
  std::unordered_map<TypeKind, std::string> collections;
  std::unordered_map<ErrorId, Message> errors;
};

extern const std::unordered_map<std::string, Messages> MESSAGES;

const Messages &messagesFor(const std::string &dialect);
const Message &messageFor(ErrorId id, const std::string &dialect);
std::string tokenName(TokenType type, const std::string &dialect);
std::string typeWord(TypeKind kind, const std::string &dialect);
std::string collectionWord(TypeKind kind, const std::string &dialect);
