declare const handleOf: unique symbol;

/** A value that stays in the module. */
export interface Handle {
	/** The value's address; 0 once the handle was freed or taken by the module. */
	readonly ptr: number;
	/** Frees the value now. A handle that is forgotten is freed by the garbage collector. */
	free(): void;
	[Symbol.dispose](): void;
}

