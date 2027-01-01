void
_RemoveLine(
  LineReference_t LineReference
){
  auto Line = &this->LineList[LineReference];
  Line->CharacterList.Close();
  this->LineList.unlrec(LineReference);
}

void
_MoveCharacterToBeginOfLine(
  _Line_t *srcLine, LineReference_t srcLineReference,
  CharacterReference_t srcCharacterReference, _Character_t *srcCharacter,
  _Line_t *dstLine, LineReference_t dstLineReference
){
  CharacterReference_t dstCharacterReference = dstLine->CharacterList.NewNode();
  dstLine->CharacterList.linkNext(dstLine->CharacterList.src, dstCharacterReference);
  _Character_t *dstCharacter = &dstLine->CharacterList[dstCharacterReference];
  _MoveAllCursors(
    srcLineReference, srcCharacterReference,
    dstLineReference, dstCharacterReference
  );
  srcLine->TotalWidth -= srcCharacter->width;
  dstLine->TotalWidth += srcCharacter->width;
  dstCharacter->width = srcCharacter->width;
  dstCharacter->data = srcCharacter->data;
  srcLine->CharacterList.unlrec(srcCharacterReference);
}
void _MoveCharacterToEndOfLine(
  _Line_t *srcLine, LineReference_t srcLineReference,
  CharacterReference_t srcCharacterReference, _Character_t *srcCharacter,
  _Line_t *dstLine, LineReference_t dstLineReference
){
  CharacterReference_t dstCharacterReference = dstLine->CharacterList.NewNode();
  dstLine->CharacterList.linkPrev(dstLine->CharacterList.dst, dstCharacterReference);
  _Character_t *dstCharacter = &dstLine->CharacterList[dstCharacterReference];
  _MoveAllCursors(
    srcLineReference, srcCharacterReference,
    dstLineReference, dstCharacterReference
  );
  srcLine->TotalWidth -= srcCharacter->width;
  dstLine->TotalWidth += srcCharacter->width;
  dstCharacter->width = srcCharacter->width;
  dstCharacter->data = srcCharacter->data;
  srcLine->CharacterList.unlrec(srcCharacterReference);
}

void _MoveCursorFreeStyle(
  Cursor_t *Cursor,
  LineReference_t dstLineReference,
  CharacterReference_t dstCharacterReference
){
  Cursor->FreeStyle.LineReference = dstLineReference;
  Cursor->FreeStyle.CharacterReference = dstCharacterReference;
}
void _MoveCursorSelection(
  Cursor_t *Cursor,
  LineReference_t dstLineReference,
  CharacterReference_t dstCharacterReference
){
  Cursor->Selection.LineReference[1] = dstLineReference;
  Cursor->Selection.CharacterReference[1] = dstCharacterReference;
  if(
    Cursor->Selection.LineReference[0] == dstLineReference &&
    Cursor->Selection.CharacterReference[0] == dstCharacterReference
  ){
    _CursorConvertSelectionToFreeStyle(Cursor, 0);
  }
}

void _MoveAllCursors(
  LineReference_t srcLineReference,
  CharacterReference_t srcCharacterReference,
  LineReference_t dstLineReference,
  CharacterReference_t dstCharacterReference
){
  CursorReference_t CursorReference = this->CursorList.GetNodeFirst();
  while(CursorReference != this->CursorList.dst){
    _CursorList_Node_t *CursorNode = this->CursorList.GetNodeByReference(CursorReference);
    Cursor_t *Cursor = &CursorNode->data;
    switch(Cursor->type){
      case CursorType::FreeStyle:{
        if(
          Cursor->FreeStyle.LineReference == srcLineReference &&
          Cursor->FreeStyle.CharacterReference == srcCharacterReference
        ){
          _MoveCursorFreeStyle(Cursor, dstLineReference, dstCharacterReference);
        }
        break;
      }
      case CursorType::Selection:{
        for(uint32_t i = 0; i < 2; i++){
          if(
            Cursor->Selection.LineReference[i] == srcLineReference &&
            Cursor->Selection.CharacterReference[i] == srcCharacterReference
          ){
            Cursor->Selection.LineReference[i] = dstLineReference;
            Cursor->Selection.CharacterReference[i] = dstCharacterReference;
          }
        }
        if(
          Cursor->Selection.LineReference[0] == Cursor->Selection.LineReference[1] &&
          Cursor->Selection.CharacterReference[0] == Cursor->Selection.CharacterReference[1]
        ){
          _CursorConvertSelectionToFreeStyle(Cursor, 0);
        }
        break;
      }
    }
    CursorReference = CursorNode->NextNodeReference;
  }
}

void _RemoveCharacter_Safe(
  LineReference_t LineReference,
  _Line_t *Line,
  CharacterReference_t CharacterReference,
  _Character_t *Character
){
  CharacterReference_t dstCharacterReference = Line->CharacterList.GetNodeByReference(CharacterReference)->PrevNodeReference;
  _MoveAllCursors(LineReference, CharacterReference, LineReference, dstCharacterReference);

  Line->TotalWidth -= Character->width;
  Line->CharacterList.unlrec(CharacterReference);
}
void _RemoveCharacter_Unsafe(
  _Line_t *Line,
  CharacterReference_t CharacterReference,
  _Character_t *Character
){
  Line->TotalWidth -= Character->width;
  Line->CharacterList.unlrec(CharacterReference);
}

/* returns 0 if left is possible */
bool _GetLineAndCharacterOfLeft(
  LineReference_t srcLineReference,
  _LineList_Node_t *srcLineNode,
  CharacterReference_t srcCharacterReference,
  LineReference_t *dstLineReference,
  _Line_t **dstLine,
  CharacterReference_t *dstCharacterReference
){
  _Line_t *srcLine = &srcLineNode->data;
  if(srcCharacterReference == srcLine->CharacterList.src){
    /* its begin of line. can we go up? */
    LineReference_t PrevLineReference = srcLineNode->PrevNodeReference;
    if(PrevLineReference != this->LineList.src){
      _Line_t *PrevLine = &this->LineList[PrevLineReference];
      *dstLineReference = PrevLineReference;
      *dstLine = PrevLine;
      *dstCharacterReference = PrevLine->CharacterList.GetNodeLast();
      return 0;
    }
    else{
      /* we are already in top */
      return 1;
    }
  }
  else{
    *dstLineReference = srcLineReference;
    *dstLine = srcLine;
    *dstCharacterReference = srcLine->CharacterList.GetNodeByReference(srcCharacterReference)->PrevNodeReference;
    return 0;
  }
}
void _GetLineAndCharacterOfLeft_Unsafe(
  LineReference_t srcLineReference,
  _LineList_Node_t *srcLineNode,
  CharacterReference_t srcCharacterReference,
  LineReference_t *dstLineReference,
  _Line_t **dstLine,
  CharacterReference_t *dstCharacterReference
){
  _Line_t *srcLine = &srcLineNode->data;
  if(srcCharacterReference == srcLine->CharacterList.src){
    /* its begin of line. can we go up? */
    LineReference_t PrevLineReference = srcLineNode->PrevNodeReference;
    _Line_t *PrevLine = &this->LineList[PrevLineReference];
    *dstLineReference = PrevLineReference;
    *dstLine = PrevLine;
    *dstCharacterReference = PrevLine->CharacterList.GetNodeLast();
  }
  else{
    *dstLineReference = srcLineReference;
    *dstLine = srcLine;
    *dstCharacterReference = srcLine->CharacterList.GetNodeByReference(srcCharacterReference)->PrevNodeReference;
  }
}
/* returns 0 if right is possible */
bool _GetLineAndCharacterOfRight(
  LineReference_t srcLineReference,
  _LineList_Node_t *srcLineNode,
  CharacterReference_t srcCharacterReference,
  LineReference_t *dstLineReference,
  _Line_t **dstLine,
  CharacterReference_t *dstCharacterReference
){
  _Line_t *srcLine = &srcLineNode->data;
  CharacterReference_t NextCharacterReference = srcLine->CharacterList.GetNodeByReference(srcCharacterReference)->NextNodeReference;
  if(NextCharacterReference == srcLine->CharacterList.dst){
    /* its end of line. can we go up? */
    LineReference_t NextLineReference = srcLineNode->NextNodeReference;
    if(NextLineReference != this->LineList.dst){
      _Line_t *NextLine = &this->LineList[NextLineReference];
      *dstLineReference = NextLineReference;
      *dstLine = NextLine;
      *dstCharacterReference = NextLine->CharacterList.src;
      return 0;
    }
    else{
      /* we are already in bottom */
      return 1;
    }
  }
  else{
    *dstLineReference = srcLineReference;
    *dstLine = srcLine;
    *dstCharacterReference = NextCharacterReference;
    return 0;
  }
}

uint32_t
_GetLineIndexByLineReference(
  LineReference_t LineReference,
  LineReference_t StartLineReference
){
  uint32_t r = 0;
  while(StartLineReference != LineReference){
    StartLineReference = this->LineList.GetNodeByReference(StartLineReference)->NextNodeReference;
    r++;
  }
  return r;
}
uint32_t
_GetCharacterIndexByCharacterReference(
  LineReference_t LineReference,
  CharacterReference_t CharacterReference,
  CharacterReference_t StartCharacterReference
){
  auto Line = &this->LineList[LineReference];
  uint32_t r = 0;
  while(StartCharacterReference != CharacterReference){
    StartCharacterReference = Line->CharacterList.GetNodeByReference(StartCharacterReference)->NextNodeReference;
    r++;
  }
  return r;
}

/* this function able to change this->LineList pointers */
/* returns 0 if success */
bool _OpenExtraLine(
  LineReference_t LineReference,
  LineReference_t *NextLineReference,
  _LineList_Node_t **NextLineNode
){
  if(this->LineList.Usage() == this->LineLimit){
    if(this->LineList.GetNodeLast() == LineReference){
      return 1;
    }
  }
  *NextLineReference = this->LineList.NewNode();
  this->LineList.linkNext(LineReference, *NextLineReference);
  *NextLineNode = this->LineList.GetNodeByReference(*NextLineReference);
  _Line_t *NextLine = &(*NextLineNode)->data;
  NextLine->TotalWidth = 0;
  _Line_t *Line = &this->LineList[LineReference];
  if(Line->IsEndLine){
    Line->IsEndLine = 0;
    NextLine->IsEndLine = 1;
  }
  else{
    NextLine->IsEndLine = 0;
  }
  NextLine->CharacterList.Open();
  if(this->LineList.Usage() > this->LineLimit){
    LineReference_t LastLineReference = this->LineList.GetNodeLast();
    _LineList_Node_t *LastLineNode = this->LineList.GetNodeByReference(LastLineReference);
    _Line_t *LastLine = &LastLineNode->data;
    LineReference_t LastPrevLineReference = LastLineNode->PrevNodeReference;
    _Line_t *LastPrevLine = &this->LineList[LastPrevLineReference];

    /* no need to check is it had earlier or not */
    LastPrevLine->IsEndLine = 1;

    CharacterReference_t LastPrevLineLastCharacterReference = LastPrevLine->CharacterList.GetNodeLast();
    CharacterReference_t LastLineCharacterReference = LastLine->CharacterList.src;
    while(LastLineCharacterReference != LastLine->CharacterList.dst){
      _MoveAllCursors(LastLineReference, LastLineCharacterReference, LastPrevLineReference, LastPrevLineLastCharacterReference);
      LastLineCharacterReference = LastLine->CharacterList.GetNodeByReference(LastLineCharacterReference)->NextNodeReference;
    }
    _RemoveLine(LastLineReference);
  }
  return 0;
}

bool
_IsLineMembersFit(
  uint32_t CharacterAmount, /* TOOD need type */
  WED_set_WidthType WidthAmount
){
  /* needed. prevents infinite loop. */
  if(CharacterAmount <= 1){
    return 1;
  }

  if(CharacterAmount > this->LineCharacterLimit){
    return 0;
  }
  if(WidthAmount > this->LineWidth){
    return 0;
  }
  return 1;
}
bool _IsLineFit(
  _Line_t *Line
){
  return _IsLineMembersFit(Line->CharacterList.Usage(), Line->TotalWidth);
}
bool _CanCharacterFitLine(
  _Line_t *Line,
  _Character_t *Character
){
  return _IsLineMembersFit(Line->CharacterList.Usage() + 1, Line->TotalWidth + Character->width);
}
CharacterReference_t _LastCharacterReferenceThatFitsToLine(LineReference_t LineReference){
  _Line_t *Line = &this->LineList[LineReference];
  uint32_t CharacterAmount = Line->CharacterList.Usage();
  uint32_t WidthAmount = Line->TotalWidth;
  CharacterReference_t CharacterReference = Line->CharacterList.GetNodeLast();
  while(1){
    if(CharacterReference == Line->CharacterList.src){
      return CharacterReference;
    }
    _CharacterList_Node_t *CharacterNode = Line->CharacterList.GetNodeByReference(CharacterReference);
    _Character_t *Character = &CharacterNode->data;
    if(_IsLineMembersFit(CharacterAmount, WidthAmount)){
      return CharacterReference;
    }
    CharacterAmount -= 1;
    WidthAmount -= Character->width;
    CharacterReference = CharacterNode->PrevNodeReference;
  }
}

void _SlideToNext(LineReference_t LineReference, _LineList_Node_t *LineNode){
  begin:
  LineReference_t NextLineReference;
  _LineList_Node_t *NextLineNode;
  bool IsLoopEntered = !_IsLineFit(&LineNode->data);
  if(IsLoopEntered && !LineNode->data.IsEndLine){
    NextLineReference = LineNode->NextNodeReference;
    _MoveAllCursors(
      NextLineReference, this->LineList[NextLineReference].CharacterList.src,
      LineReference, LineNode->data.CharacterList.GetNodeLast()
    );
  }
  while(!_IsLineFit(&LineNode->data)){
    if(LineNode->data.IsEndLine){
      /* if line has endline we need to create new line to slide */
      if(_OpenExtraLine(LineReference, &NextLineReference, &NextLineNode)){
        CharacterReference_t dstCharacterReference = _LastCharacterReferenceThatFitsToLine(LineReference);
        CharacterReference_t srcCharacterReference = LineNode->data.CharacterList.GetNodeLast();
        do{
          _CharacterList_Node_t *srcCharacterNode = LineNode->data.CharacterList.GetNodeByReference(srcCharacterReference);
          _MoveAllCursors(LineReference, srcCharacterReference, LineReference, dstCharacterReference);
          CharacterReference_t srcCharacterReference_temp = srcCharacterNode->PrevNodeReference;
          _RemoveCharacter_Unsafe(&LineNode->data, srcCharacterReference, &srcCharacterNode->data);
          srcCharacterReference = srcCharacterReference_temp;
        }while(srcCharacterReference != dstCharacterReference);
        return;
      }
      /* that function maybe changed line address so lets get it again */
      LineNode = this->LineList.GetNodeByReference(LineReference);
    }
    else{
      NextLineReference = LineNode->NextNodeReference;
      NextLineNode = this->LineList.GetNodeByReference(NextLineReference);
    }
    CharacterReference_t CharacterReference = LineNode->data.CharacterList.GetNodeLast();
    _Character_t *Character = &LineNode->data.CharacterList[CharacterReference];
    _MoveCharacterToBeginOfLine(
      &LineNode->data,
      LineReference,
      CharacterReference,
      Character,
      &NextLineNode->data,
      NextLineReference
    );
  }
  if(IsLoopEntered){
    LineReference = NextLineReference;
    LineNode = NextLineNode;
    goto begin;
  }
}

void _LineSlideBackFromNext(
  LineReference_t LineReference,
  _LineList_Node_t *LineNode,
  LineReference_t NextLineReference,
  _LineList_Node_t *NextLineNode
){
  Begin:
  CharacterReference_t NextCharacterReference = NextLineNode->data.CharacterList.GetNodeFirst();
  if(
    NextCharacterReference == NextLineNode->data.CharacterList.dst ||
    _CanCharacterFitLine(&LineNode->data, &NextLineNode->data.CharacterList[NextCharacterReference])
  ){
    _MoveAllCursors(
      NextLineReference, NextLineNode->data.CharacterList.src,
      LineReference, LineNode->data.CharacterList.GetNodeLast()
    );
  }
  NextCharacter:
  NextCharacterReference = NextLineNode->data.CharacterList.GetNodeFirst();
  if(NextCharacterReference == NextLineNode->data.CharacterList.dst){
    bool IsEndLine = NextLineNode->data.IsEndLine;
    _RemoveLine(NextLineReference);
    if(IsEndLine){
      LineNode->data.IsEndLine = 1;
      return;
    }
    else{
      NextLineReference = LineNode->NextNodeReference;
      NextLineNode = this->LineList.GetNodeByReference(NextLineReference);
      goto Begin;
    }
  }
  _CharacterList_Node_t *NextCharacterNode = NextLineNode->data.CharacterList.GetNodeByReference(NextCharacterReference);
  _Character_t *NextCharacter = &NextCharacterNode->data;
  if(_CanCharacterFitLine(&LineNode->data, NextCharacter)){
    _MoveCharacterToEndOfLine(&NextLineNode->data, NextLineReference, NextCharacterReference, NextCharacter, &LineNode->data, LineReference);
    goto NextCharacter;
  }
  if(NextLineNode->data.IsEndLine){
    return;
  }
  LineReference = NextLineReference;
  LineNode = NextLineNode;
  NextLineReference = LineNode->NextNodeReference;
  NextLineNode = this->LineList.GetNodeByReference(NextLineReference);
  goto Begin;
}

void _LineIsDecreased(LineReference_t LineReference, _LineList_Node_t *LineNode){
  LineReference_t PrevLineReference = LineNode->PrevNodeReference;
  if(PrevLineReference != this->LineList.src){
    _LineList_Node_t *PrevLineNode = this->LineList.GetNodeByReference(PrevLineReference);
    if(PrevLineNode->data.IsEndLine){
      goto ToNext;
    }
    _LineSlideBackFromNext(PrevLineReference, PrevLineNode, LineReference, LineNode);
  }
  else{
    ToNext:
    if(LineNode->data.IsEndLine){
      return;
    }
    LineReference_t NextLineReference = LineNode->NextNodeReference;
    _LineList_Node_t *NextLineNode = this->LineList.GetNodeByReference(NextLineReference);
    _LineSlideBackFromNext(LineReference, LineNode, NextLineReference, NextLineNode);
  }
}

void _LineIsIncreased(LineReference_t LineReference, _LineList_Node_t *LineNode){
  _LineIsDecreased(LineReference, LineNode);
  _SlideToNext(LineReference, LineNode);
}

void _CursorIsTriggered(Cursor_t *Cursor){
  /* this function must be called when something is changed or could change */
  switch(Cursor->type){
    case CursorType::FreeStyle:{
      Cursor->FreeStyle.PreferredWidth = -1;
      break;
    }
    case CursorType::Selection:{
      Cursor->Selection.PreferredWidth = -1;
      break;
    }
  }
}

void _GetCharacterFromLineByWidth(
  _Line_t *Line,
  uint32_t Width,
  CharacterReference_t *pCharacterReference
){
  uint32_t iWidth = 0;
  CharacterReference_t CharacterReference = Line->CharacterList.src;
  while(1){
    CharacterReference_t NextCharacterReference = Line->CharacterList.GetNodeByReference(CharacterReference)->NextNodeReference;
    if(NextCharacterReference == Line->CharacterList.dst){
      /* lets return Character */
      *pCharacterReference = CharacterReference;
      return;
    }
    else{
      _Character_t *NextCharacter = &Line->CharacterList[NextCharacterReference];
      if((iWidth + NextCharacter->width) >= Width){
        /* we need to return Character or NextCharacter depends about how close to Width */
        uint32_t CurrentDiff = Width - iWidth;
        uint32_t NextDiff = iWidth + NextCharacter->width - Width;
        if(CurrentDiff <= NextDiff){
          /* lets return Character */
          *pCharacterReference = CharacterReference;
          return;
        }
        else{
          /* lets return NextCharacter */
          *pCharacterReference = NextCharacterReference;
          return;
        }
      }
      else{
        /* lets loop more */
        iWidth += NextCharacter->width;
        CharacterReference = NextCharacterReference;
      }
    }
  }
}

uint32_t _CalculatePositionOfCharacterInLine(_Line_t *Line, CharacterReference_t pCharacterReference){
  uint32_t Width = 0;
  CharacterReference_t CharacterReference = Line->CharacterList.GetNodeFirst();
  while(1){
    _CharacterList_Node_t *CharacterNode = Line->CharacterList.GetNodeByReference(CharacterReference);
    _Character_t *Character = &CharacterNode->data;
    Width += Character->width;
    if(CharacterReference == pCharacterReference){
      break;
    }
    CharacterReference = CharacterNode->NextNodeReference;
  }
  return Width;
}

void _CalculatePreferredWidthIfNeeded(
  _Line_t *Line,
  CharacterReference_t CharacterReference,
  uint32_t *PreferredWidth
){
  if(*PreferredWidth != -1){
    /* no need */
    return;
  }
  if(CharacterReference == Line->CharacterList.src){
    /* cursor is in begin so PreferredWidth must be 0 */
    *PreferredWidth = 0;
  }
  else{
    *PreferredWidth = _CalculatePositionOfCharacterInLine(
      Line,
      CharacterReference
    );
  }
}

void _CursorConvertFreeStyleToSelection(
  Cursor_t *Cursor,
  LineReference_t LineReference,
  CharacterReference_t CharacterReference,
  uint32_t PreferredWidth
){
  if(
    Cursor->FreeStyle.LineReference == LineReference &&
    Cursor->FreeStyle.CharacterReference == CharacterReference
  ){
    return;
  }
  Cursor->type = CursorType::Selection;
  Cursor->Selection.PreferredWidth = PreferredWidth;
  Cursor->Selection.LineReference[0] = Cursor->FreeStyle.LineReference;
  Cursor->Selection.CharacterReference[0] = Cursor->FreeStyle.CharacterReference;
  Cursor->Selection.LineReference[1] = LineReference;
  Cursor->Selection.CharacterReference[1] = CharacterReference;
}

void _CursorConvertSelectionToFreeStyle(Cursor_t *Cursor, bool Direction){
  Cursor->type = CursorType::FreeStyle;
  LineReference_t LineReference = Cursor->Selection.LineReference[Direction];
  CharacterReference_t CharacterReference = Cursor->Selection.CharacterReference[Direction];
  uint32_t PreferredWidth = Cursor->Selection.PreferredWidth;
  Cursor->FreeStyle.LineReference = LineReference;
  Cursor->FreeStyle.CharacterReference = CharacterReference;
  Cursor->FreeStyle.PreferredWidth = PreferredWidth;
}

void _CursorDeleteSelectedAndMakeCursorFreeStyle(Cursor_t *Cursor){
  bool Direction;
  LineReference_t LineReference0;
  LineReference_t LineReference;
  if(Cursor->Selection.LineReference[0] != Cursor->Selection.LineReference[1]){
    /* lets compare lines */
    if(this->LineList.IsNodeReferenceFronter(
      Cursor->Selection.LineReference[0],
      Cursor->Selection.LineReference[1])
    ){
      LineReference0 = Cursor->Selection.LineReference[1];
      LineReference = Cursor->Selection.LineReference[0];
      Direction = 1;
    }
    else{
      LineReference0 = Cursor->Selection.LineReference[0];
      LineReference = Cursor->Selection.LineReference[1];
      Direction = 0;
    }
  }
  else{
    /* lets compare characters */
    LineReference0 = Cursor->Selection.LineReference[0];
    LineReference = Cursor->Selection.LineReference[0];
    _Line_t *Line = &this->LineList[Cursor->Selection.LineReference[0]];
    if(Line->CharacterList.IsNodeReferenceFronter(
      Cursor->Selection.CharacterReference[0],
      Cursor->Selection.CharacterReference[1])
    ){
      Direction = 1;
    }
    else{
      Direction = 0;
    }
  }
  CharacterReference_t CharacterReference0 = Cursor->Selection.CharacterReference[Direction];
  CharacterReference_t CharacterReference = Cursor->Selection.CharacterReference[Direction ^ 1];
  _CursorConvertSelectionToFreeStyle(Cursor, Direction);
  while(1){
    _LineList_Node_t *LineNode = this->LineList.GetNodeByReference(LineReference);
    _Line_t *Line = &LineNode->data;
    _Character_t *Character = &Line->CharacterList[CharacterReference];
    _MoveAllCursors(
      LineReference,
      CharacterReference,
      LineReference0,
      CharacterReference0
    );
    LineReference_t dstLineReference;
    _Line_t *dstLine;
    CharacterReference_t dstCharacterReference;
    if(CharacterReference != Line->CharacterList.src){
      _GetLineAndCharacterOfLeft_Unsafe(
        LineReference,
        LineNode,
        CharacterReference,
        &dstLineReference,
        &dstLine,
        &dstCharacterReference
      );
      _RemoveCharacter_Unsafe(Line, CharacterReference, Character);
      if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
        /* we did reach where we go */
        _LineIsDecreased(LineReference, LineNode);
        return;
      }
    }
    else{
      /* we need to delete something from previous line */
      BeginOfCharacterReferenceIsFirst:
      dstLineReference = LineNode->PrevNodeReference;
      dstLine = &this->LineList[dstLineReference];
      dstCharacterReference = dstLine->CharacterList.GetNodeLast();
      if(dstLine->IsEndLine == 1){
        if(dstLine->CharacterList.Usage() == 0){
          /* lets delete line */
          _MoveAllCursors(
            dstLineReference,
            dstCharacterReference,
            LineReference,
            CharacterReference
          );
          _RemoveLine(dstLineReference);
          if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
            /* we did reach where we go */
            _LineIsDecreased(LineReference, LineNode);
            return;
          }
          goto BeginOfCharacterReferenceIsFirst;
        }
        else{
          dstLine->IsEndLine = 0;
          if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
            /* we did reach where we go */
            _LineIsDecreased(LineReference, LineNode);
            return;
          }
        }
      }
      else{
        /* nothing to delete */
        if(dstLineReference == LineReference0 && dstCharacterReference == CharacterReference0){
          /* we did reach where we go */
          _LineIsDecreased(LineReference, LineNode);
          return;
        }
      }
    }
    if(LineReference != dstLineReference){
      /* we got other line */
      LineReference = dstLineReference;
    }
    CharacterReference = dstCharacterReference;
  }
}
