#if PLATFORM_MAC

#import <AppKit/AppKit.h>
#import <objc/runtime.h>

static void UE4SwizzleMethod(Class Cls, SEL OrigSel, SEL SwizzledSel)
{
	Method Orig = class_getInstanceMethod(Cls, OrigSel);
	Method Swizzled = class_getInstanceMethod(Cls, SwizzledSel);
	if (Orig && Swizzled)
	{
		method_exchangeImplementations(Orig, Swizzled);
	}
}

static inline void UE4RunOnMainSync(dispatch_block_t Block)
{
	if ([NSThread isMainThread])
	{
		Block();
	}
	else
	{
		dispatch_sync(dispatch_get_main_queue(), Block);
	}
}

@implementation NSApplication (UE4MainThreadMenuFix)

+ (void)load
{
	static dispatch_once_t onceToken;
	dispatch_once(&onceToken, ^{
		UE4SwizzleMethod(self, @selector(setMainMenu:), @selector(ue4_setMainMenu:));
		UE4SwizzleMethod(self, @selector(setWindowsMenu:), @selector(ue4_setWindowsMenu:));
		UE4SwizzleMethod(self, @selector(setServicesMenu:), @selector(ue4_setServicesMenu:));
	});
}

- (void)ue4_setMainMenu:(NSMenu*)menu
{
	UE4RunOnMainSync(^{ [self ue4_setMainMenu:menu]; });
}

- (void)ue4_setWindowsMenu:(NSMenu*)menu
{
	UE4RunOnMainSync(^{ [self ue4_setWindowsMenu:menu]; });
}

- (void)ue4_setServicesMenu:(NSMenu*)menu
{
	UE4RunOnMainSync(^{ [self ue4_setServicesMenu:menu]; });
}

@end

@implementation NSMenu (UE4MainThreadMenuFix)

+ (void)load
{
	static dispatch_once_t onceToken;
	dispatch_once(&onceToken, ^{
		UE4SwizzleMethod(self, @selector(addItem:), @selector(ue4_addItem:));
		UE4SwizzleMethod(self, @selector(insertItem:atIndex:), @selector(ue4_insertItem:atIndex:));
		UE4SwizzleMethod(self, @selector(addItemWithTitle:action:keyEquivalent:), @selector(ue4_addItemWithTitle:action:keyEquivalent:));
		UE4SwizzleMethod(self, @selector(insertItemWithTitle:action:keyEquivalent:atIndex:), @selector(ue4_insertItemWithTitle:action:keyEquivalent:atIndex:));
		UE4SwizzleMethod(self, @selector(removeItem:), @selector(ue4_removeItem:));
		UE4SwizzleMethod(self, @selector(removeItemAtIndex:), @selector(ue4_removeItemAtIndex:));
		UE4SwizzleMethod(self, @selector(removeAllItems), @selector(ue4_removeAllItems));
		UE4SwizzleMethod(self, @selector(setSubmenu:forItem:), @selector(ue4_setSubmenu:forItem:));
		UE4SwizzleMethod(self, @selector(setTitle:), @selector(ue4_setTitle:));
		UE4SwizzleMethod(self, @selector(update), @selector(ue4_update));
		UE4SwizzleMethod(self, @selector(itemWithTitle:), @selector(ue4_itemWithTitle:));
		UE4SwizzleMethod(self, @selector(itemWithTag:), @selector(ue4_itemWithTag:));
		UE4SwizzleMethod(self, @selector(itemAtIndex:), @selector(ue4_itemAtIndex:));
		UE4SwizzleMethod(self, @selector(indexOfItem:), @selector(ue4_indexOfItem:));
		UE4SwizzleMethod(self, @selector(indexOfItemWithTag:), @selector(ue4_indexOfItemWithTag:));
		UE4SwizzleMethod(self, @selector(indexOfItemWithTitle:), @selector(ue4_indexOfItemWithTitle:));
		UE4SwizzleMethod(self, @selector(numberOfItems), @selector(ue4_numberOfItems));
		UE4SwizzleMethod(self, @selector(itemArray), @selector(ue4_itemArray));
	});
}

- (void)ue4_addItem:(NSMenuItem*)newItem
{
	UE4RunOnMainSync(^{ [self ue4_addItem:newItem]; });
}

- (void)ue4_insertItem:(NSMenuItem*)newItem atIndex:(NSInteger)index
{
	UE4RunOnMainSync(^{ [self ue4_insertItem:newItem atIndex:index]; });
}

- (NSMenuItem*)ue4_addItemWithTitle:(NSString*)string action:(SEL)selector keyEquivalent:(NSString*)charCode
{
	__block NSMenuItem* Result = nil;
	UE4RunOnMainSync(^{ Result = [[self ue4_addItemWithTitle:string action:selector keyEquivalent:charCode] retain]; });
	return [Result autorelease];
}

- (NSMenuItem*)ue4_insertItemWithTitle:(NSString*)string action:(SEL)selector keyEquivalent:(NSString*)charCode atIndex:(NSInteger)index
{
	__block NSMenuItem* Result = nil;
	UE4RunOnMainSync(^{ Result = [[self ue4_insertItemWithTitle:string action:selector keyEquivalent:charCode atIndex:index] retain]; });
	return [Result autorelease];
}

- (void)ue4_removeItem:(NSMenuItem*)item
{
	UE4RunOnMainSync(^{ [self ue4_removeItem:item]; });
}

- (void)ue4_removeItemAtIndex:(NSInteger)index
{
	UE4RunOnMainSync(^{ [self ue4_removeItemAtIndex:index]; });
}

- (void)ue4_removeAllItems
{
	UE4RunOnMainSync(^{ [self ue4_removeAllItems]; });
}

- (void)ue4_setSubmenu:(NSMenu*)menu forItem:(NSMenuItem*)item
{
	UE4RunOnMainSync(^{ [self ue4_setSubmenu:menu forItem:item]; });
}

- (void)ue4_setTitle:(NSString*)title
{
	UE4RunOnMainSync(^{ [self ue4_setTitle:title]; });
}

- (void)ue4_update
{
	UE4RunOnMainSync(^{ [self ue4_update]; });
}

- (NSMenuItem*)ue4_itemWithTitle:(NSString*)title
{
	__block NSMenuItem* Result = nil;
	UE4RunOnMainSync(^{ Result = [[self ue4_itemWithTitle:title] retain]; });
	return [Result autorelease];
}

- (NSMenuItem*)ue4_itemWithTag:(NSInteger)tag
{
	__block NSMenuItem* Result = nil;
	UE4RunOnMainSync(^{ Result = [[self ue4_itemWithTag:tag] retain]; });
	return [Result autorelease];
}

- (NSMenuItem*)ue4_itemAtIndex:(NSInteger)index
{
	__block NSMenuItem* Result = nil;
	UE4RunOnMainSync(^{ Result = [[self ue4_itemAtIndex:index] retain]; });
	return [Result autorelease];
}

- (NSInteger)ue4_indexOfItem:(NSMenuItem*)item
{
	__block NSInteger Result = -1;
	UE4RunOnMainSync(^{ Result = [self ue4_indexOfItem:item]; });
	return Result;
}

- (NSInteger)ue4_indexOfItemWithTag:(NSInteger)tag
{
	__block NSInteger Result = -1;
	UE4RunOnMainSync(^{ Result = [self ue4_indexOfItemWithTag:tag]; });
	return Result;
}

- (NSInteger)ue4_indexOfItemWithTitle:(NSString*)title
{
	__block NSInteger Result = -1;
	UE4RunOnMainSync(^{ Result = [self ue4_indexOfItemWithTitle:title]; });
	return Result;
}

- (NSInteger)ue4_numberOfItems
{
	__block NSInteger Result = 0;
	UE4RunOnMainSync(^{ Result = [self ue4_numberOfItems]; });
	return Result;
}

- (NSArray<NSMenuItem*>*)ue4_itemArray
{
	__block NSArray<NSMenuItem*>* Result = nil;
	UE4RunOnMainSync(^{ Result = [[self ue4_itemArray] retain]; });
	return [Result autorelease];
}

@end

#endif
