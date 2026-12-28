	stackPointer = instance.exports.__stack_pointer;
	idle = stackPointer.value;
	if (typeof WebAssembly.promising === "function") taskRun = WebAssembly.promising(instance.exports.mete_web_task_run);
